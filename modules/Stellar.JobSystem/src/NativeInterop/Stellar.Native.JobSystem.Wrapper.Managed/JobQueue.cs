using Stellar.JobSystem.Jobs;
using Stellar.JobSystem.Native;
using Stellar.Kernel.JobSystem;

namespace Stellar.JobSystem;

/// <summary>
/// The ready queue of a <see cref="JobSystem"/>: jobs whose dependencies have completed, highest priority first.
/// </summary>
/// <remarks>
/// The queue holds ready work only. A job enqueued here skips the planner, so its dependencies are not looked at; use
/// <see cref="JobScheduler.Schedule(IJob)"/> for a job that must wait for others.
/// </remarks>
public sealed unsafe class JobQueue
    : IJobQueue
{
    private readonly SystemHandle _system;
    private readonly nint _handle;
    private readonly JobBridge _bridge;

    internal JobQueue(SystemHandle system, nint handle, JobBridge bridge)
    {
        _system = system;
        _handle = handle;
        _bridge = bridge;
    }

    private nint Handle => _system.Of(_handle);

    /// <inheritdoc />
    /// <remarks>Jobs some of whose pieces have not been taken by a thread yet; C++ jobs too.</remarks>
    public int JobCount
    {
        get
        {
            uint count;
            Exports.Check(Exports.stellar_jobsystem_queue_get_job_count(Handle, &count));
            return checked((int)count);
        }
    }

    /// <inheritdoc />
    public bool IsEmpty => JobCount == 0;

    /// <inheritdoc />
    public void Enqueue(IJob job)
    {
        ArgumentNullException.ThrowIfNull(job);
        _bridge.Give(job, [], desc => Exports.stellar_jobsystem_queue_enqueue(Handle, desc));
    }

    /// <inheritdoc />
    /// <remarks>Only a C# job no thread has started.</remarks>
    public bool TryDequeue(out IJob job)
    {
        return _bridge.TryTake(Handle, out job);
    }

    /// <inheritdoc />
    /// <remarks>Jobs some piece of which has started stay.</remarks>
    public void Clear()
    {
        Exports.Check(Exports.stellar_jobsystem_queue_clear(Handle));
    }
}
