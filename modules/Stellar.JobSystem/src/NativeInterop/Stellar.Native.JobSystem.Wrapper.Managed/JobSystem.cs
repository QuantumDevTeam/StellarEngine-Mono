using Stellar.JobSystem.Jobs;
using Stellar.JobSystem.Native;
using Stellar.Kernel.FailureSystem;
using Stellar.Kernel.Interop;
using Stellar.Kernel.JobSystem;
using Stellar.Kernel.Lifecycle;

namespace Stellar.JobSystem;

/// <summary>
/// The job system of one engine: worker threads, a ready queue and a planner of dependencies, all in the native part
/// (Stellar.Native.JobSystem), so C# and C++ jobs share threads and wait for each other.
/// </summary>
/// <remarks>
/// <para>
/// The system is autonomous: once <see cref="JobThreadPool.Start"/> has run, its threads wait for work beside the main
/// loop. A job given to <see cref="JobScheduler.Schedule(IJob)"/> runs as soon as every job it depends on has
/// completed; nobody has to start it. A thread that waits runs jobs meanwhile.
/// </para>
/// <para>
/// A failed job is reported to the failure system and cancels every job that depends on it. The cancelled ones say why
/// (<see cref="JobState.CancelReasons"/>) and because of which job (<see cref="JobState.Cause"/>).
/// </para>
/// </remarks>
public sealed unsafe class JobSystem
    : IJobSystem
{
    /// <summary>
    /// The kind of the failures of jobs.
    /// </summary>
    public static readonly FailureKind FailureKind = new("jobs");

    private readonly SystemHandle _system;
    private readonly JobBridge _bridge;
    private readonly JobFailures _failures;
    private int _disposed;

    /// <summary>
    /// Creates a system, its threads not started yet.
    /// </summary>
    /// <param name="batch">Pieces a thread takes from the queue at once; 0 for the default (8).</param>
    /// <param name="history">
    /// Ended jobs remembered for jobs that depend on them later; 0 for the default (4096). A job depending on one
    /// forgotten since is cancelled with <see cref="JobCancelReasons.UnknownDependency"/>.
    /// </param>
    /// <param name="engine">The engine the jobs run in: the threads enter its <see cref="EngineScope"/>.</param>
    /// <param name="failures">Where failed and cancelled jobs are reported; a catcher of its own if <c>null</c>.</param>
    /// <exception cref="NativeCoreException">The native part could not create it.</exception>
    public JobSystem(int batch = 0, int history = 0, IEngineInstance? engine = null, IFailureSystem? failures = null)
    {
        ArgumentOutOfRangeException.ThrowIfNegative(batch);
        ArgumentOutOfRangeException.ThrowIfNegative(history);

        var desc = new NativeJobSystemDesc
        {
            Size = (uint)sizeof(NativeJobSystemDesc), Batch = (uint)batch, History = (uint)history
        };
        nint native;
        Exports.Check(Exports.stellar_jobsystem_create(&desc, &native));
        _system = new SystemHandle(native);

        nint scheduler, queue, pool;
        Exports.Check(Exports.stellar_jobsystem_get_scheduler(native, &scheduler));
        Exports.Check(Exports.stellar_jobsystem_get_queue(native, &queue));
        Exports.Check(Exports.stellar_jobsystem_get_pool(native, &pool));

        _failures = new JobFailures(this, failures);
        _bridge = new JobBridge(engine, OnEnded);

        Scheduler = new JobScheduler(_system, scheduler, _bridge);
        Queue = new JobQueue(_system, queue, _bridge);
        Pool = new JobThreadPool(_system, pool, Queue, _bridge);
        _bridge.Sender = Scheduler;
    }

    /// <summary>
    /// Gets the number of threads a system should have on this machine: one per core, less the main thread.
    /// </summary>
    public static int DefaultThreadCount => Math.Max(1, Environment.ProcessorCount - 1);

    /// <summary>
    /// Gets the planner of jobs.
    /// </summary>
    public JobScheduler Scheduler { get; }

    /// <summary>
    /// Gets the worker threads.
    /// </summary>
    public JobThreadPool Pool { get; }

    /// <summary>
    /// Gets the ready queue (also <see cref="IThreadPool.JobQueue"/> of <see cref="Pool"/>).
    /// </summary>
    public JobQueue Queue { get; }

    /// <summary>
    /// Gets the catcher failed and cancelled jobs are reported to.
    /// </summary>
    public Catcher Catcher => _failures.Catcher;

    IJobScheduler IJobSystem.Scheduler => Scheduler;

    IThreadPool IJobSystem.Pool => Pool;

    /// <inheritdoc />
    public int PendingCount
    {
        get
        {
            uint count;
            Exports.Check(Exports.stellar_jobsystem_get_pending_count(_system.Value, &count));
            return checked((int)count);
        }
    }

    /// <inheritdoc />
    /// <remarks>A handler that throws is reported to <see cref="Catcher"/>; the other handlers still run.</remarks>
    public event Action<JobState>? Ended;

    private void OnEnded(JobState state)
    {
        _failures.Report(state);

        if (Ended is not { } ended) return;
        foreach (Action<JobState> handler in ended.GetInvocationList().Cast<Action<JobState>>())
            try
            {
                handler(state);
            }
            catch (Exception exception)
            {
                _failures.ReportHandler(exception);
            }
    }

    /// <summary>
    /// Stops the threads (running pieces finish, their tokens are cancelled), cancels every job left with
    /// <see cref="JobCancelReasons.Reset"/> and frees the native part.
    /// </summary>
    public void Dispose()
    {
        if (Interlocked.Exchange(ref _disposed, 1) != 0) return;

        try
        {
            Scheduler.StopAndDrain();
        }
        catch (ObjectDisposedException)
        {
            // Bridge already disposed; nothing to cancel
        }

        try
        {
            Scheduler.StopAndDrain();
        }
        catch (ObjectDisposedException)
        {
            // System already closed; the scheduler is a stale wrapper
        }
        catch (TimeoutException ex)
        {
            // Workers didn't stop in time. Destroy the native part anyway to avoid a leak;
            // stale pieces may leak native memory, but the process is shutting down.
            _failures.ReportHandler(ex);
        }

        nint native = _system.Close();
        try
        {
            // The parts refuse calls from here on
            if (native != 0)
                Exports.Check(Exports.stellar_jobsystem_destroy(native));
        }
        finally
        {
            _bridge.Dispose();
            _failures.Dispose();
        }
    }
}
