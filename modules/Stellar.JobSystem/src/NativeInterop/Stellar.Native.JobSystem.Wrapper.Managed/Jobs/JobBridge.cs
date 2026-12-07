using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

using Stellar.JobSystem.Native;
using Stellar.Kernel;
using Stellar.Kernel.Interop;
using Stellar.Kernel.JobSystem;
using Stellar.Kernel.Lifecycle;
using Stellar.Kernel.Quantization;

namespace Stellar.JobSystem.Jobs;

/// <summary>
/// Gives C# jobs to the native part and runs them when it calls back: the native part sees a <see cref="GCHandle"/>
/// and two function pointers, never the job.
/// </summary>
/// <remarks>
/// A job is described once (<see cref="Give"/>); the native part calls <see cref="ExecuteJob"/> for each piece on its
/// threads, and <see cref="JobFinished"/> once when the job ended, which frees the handle. A job taken out of the queue
/// is not told: <see cref="TryTake"/> frees the handle.
/// </remarks>
internal sealed unsafe class JobBridge
    : IDisposable
{
    /// <summary>Gives a described job to one export.</summary>
    internal delegate NativeResult Submitter(NativeJobDesc* desc);

    // Given to native as the data of a job
    private sealed class Entry(JobBridge bridge, IJob job)
    {
        public readonly JobBridge Bridge = bridge;
        public readonly IJob Job = job;
        public Exception? Exception;
    }

    private readonly IEngineInstance? _engine;
    private readonly Action<JobState> _ended;
    private readonly Lock _disposeLock = new();
    private CancellationTokenSource _cancellation = new();
    private bool _disposed;

    /// <summary>
    /// Creates a bridge.
    /// </summary>
    /// <param name="engine">The engine the jobs run in: the threads enter its <see cref="EngineScope"/>.</param>
    /// <param name="ended">Told once for every job that ended, on the thread that ended it.</param>
    public JobBridge(IEngineInstance? engine, Action<JobState> ended)
    {
        _engine = engine;
        _ended = ended;
    }

    /// <summary>
    /// Gets or sets the sender the contexts of the jobs show: the scheduler.
    /// </summary>
    public IQuantumObject? Sender { get; set; }

    /// <summary>
    /// Describes a job and gives it to an export.
    /// </summary>
    /// <exception cref="InvalidOperationException">A job with the same identifier has not ended yet.</exception>
    public void Give(IJob job, Identifier[] dependencies, Submitter submit)
    {
        uint count = (uint)Math.Max(0, job.Count);
        uint grain = (uint)Math.Max(1, job.Grain);

        GCHandle handle = GCHandle.Alloc(new Entry(this, job));
        bool transferred = false;
        try
        {
            fixed (Identifier* keys = dependencies)
            {
                var desc = new NativeJobDesc
                {
                    Size = (uint)sizeof(NativeJobDesc),
                    Priority = job.Priority,
                    Key = job.UID,
                    Count = count,
                    Grain = grain,
                    Execute = &ExecuteJob,
                    Finished = &JobFinished,
                    Data = GCHandle.ToIntPtr(handle),
                    Dependencies = keys,
                    DependencyCount = (uint)dependencies.Length
                };

                NativeResult result = submit(&desc);
                if (result == NativeResult.Ok)
                {
                    // From here on the native part owns the handle; JobFinished frees it.
                    transferred = true;
                    return;
                }

                if (result == NativeResult.AlreadyExists)
                    throw new InvalidOperationException($"A job with the identifier {job.UID} has not ended yet");

                Exports.Check(result);
            }
        }
        finally
        {
            if (!transferred)
                handle.Free();
        }
    }

    /// <summary>
    /// Takes the first ready C# job that has not started out of a queue.
    /// </summary>
    public bool TryTake(nint queue, out IJob job)
    {
        nint data;
        Identifier key;
        int taken;
        if (!Exports.Ask(Exports.stellar_jobsystem_queue_take(queue, &ExecuteJob, &data, &key, &taken), taken))
        {
            job = null!;
            return false;
        }

        GCHandle handle = GCHandle.FromIntPtr(data);
        try
        {
            job = ((Entry)handle.Target!).Job;
        }
        finally
        {
            handle.Free();
        }

        return true;
    }

    /// <summary>
    /// Gives the jobs started from now on a new token, if the current one was canceled. The old one is not disposed:
    /// running jobs hold it.
    /// </summary>
    public void RenewCancellation()
    {
        lock (_disposeLock)
        {
            if (_disposed) return;
            if (!_cancellation.IsCancellationRequested) return;
            Interlocked.Exchange(ref _cancellation, new CancellationTokenSource());
        }
    }

    /// <summary>
    /// Asks the running jobs to stop early.
    /// </summary>
    public void CancelRunning()
    {
        CancellationTokenSource cts;
        lock (_disposeLock)
        {
            if (_disposed) return;
            cts = _cancellation;
        }

        try
        {
            cts.Cancel();
        }
        catch (ObjectDisposedException)
        {
            // Raced with Dispose; nothing left to cancel.
        }
    }

    [UnmanagedCallersOnly(CallConvs = [typeof(CallConvCdecl)])]
    private static NativeResult ExecuteJob(nint data, uint begin, uint end)
    {
        // Nothing may be thrown into native code
        try
        {
            var entry = (Entry)GCHandle.FromIntPtr(data).Target!;
            return entry.Bridge.Execute(entry, begin, end);
        }
        catch
        {
            return NativeResult.Unknown;
        }
    }

    private NativeResult Execute(Entry entry, uint begin, uint end)
    {
        CancellationToken token;
        lock (_disposeLock)
        {
            if (_disposed) return NativeResult.Unknown;
            token = _cancellation.Token;
        }

        IEngineInstance? previous = EngineScope.Current;
        bool enter = _engine is not null && !ReferenceEquals(previous, _engine);
        EngineScope.Scope scope = enter ? EngineScope.Enter(_engine) : default;
        try
        {
            var context = new JobContext(entry.Job, Sender, token);
            entry.Job.Execute(context, (int)begin, (int)end);

            return NativeResult.Ok;
        }
        catch (Exception exception)
        {
            // Several pieces may fail at once: the first exception is the one told
            Interlocked.CompareExchange(ref entry.Exception, exception, null);
            return NativeResult.Unknown;
        }
        finally
        {
            if (enter) scope.Dispose();
        }
    }

    [UnmanagedCallersOnly(CallConvs = [typeof(CallConvCdecl)])]
    private static void JobFinished(nint data, NativeJobResult* result)
    {
        GCHandle handle = GCHandle.FromIntPtr(data);
        try
        {
            var entry = (Entry)handle.Target!;
            var state = new JobState(
                entry.Job.UID,
                result->Status,
                result->CancelReasons,
                result->Cause,
                result->Code,
                result->Message,
                entry.Exception);
            entry.Bridge._ended(state);
        }
        catch
        {
            // Nothing may be thrown into native code
        }
        finally
        {
            try
            {
                handle.Free();
            }
            catch
            {
                // The handle was already invalid; nothing else to do
            }
        }
    }

    /// <summary>
    /// Frees the token of the running jobs.
    /// </summary>
    public void Dispose()
    {
        lock (_disposeLock)
        {
            if (_disposed) return;
            _disposed = true;
            _cancellation.Dispose();
        }
    }
}
