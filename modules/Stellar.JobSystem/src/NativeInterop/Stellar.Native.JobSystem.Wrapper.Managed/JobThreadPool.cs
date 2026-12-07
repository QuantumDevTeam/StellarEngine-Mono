using Stellar.JobSystem.Jobs;
using Stellar.JobSystem.Native;
using Stellar.Kernel.JobSystem;

namespace Stellar.JobSystem;

/// <summary>
/// The worker threads of a <see cref="JobSystem"/>. They are native threads: they sleep while the queue is empty and
/// take a batch of pieces at once when it is not.
/// </summary>
public sealed unsafe class JobThreadPool
    : IThreadPool
{
    private readonly SystemHandle _system;
    private readonly nint _handle;
    private readonly JobBridge _bridge;

    internal JobThreadPool(SystemHandle system, nint handle, JobQueue queue, JobBridge bridge)
    {
        _system = system;
        _handle = handle;
        _bridge = bridge;
        JobQueue = queue;
    }

    private nint Handle => _system.Of(_handle);

    /// <inheritdoc />
    public IJobQueue JobQueue { get; }

    /// <inheritdoc />
    public int ThreadCount
    {
        get
        {
            uint count;
            Exports.Check(Exports.stellar_jobsystem_pool_get_thread_count(Handle, &count));
            return checked((int)count);
        }
    }

    /// <summary>
    /// Gets whether the pool has threads.
    /// </summary>
    public bool IsRunning => ThreadCount > 0;

    /// <inheritdoc />
    /// <remarks>If already started - should be stopped by native logic</remarks>
    public void Start(int threadCount)
    {
        ArgumentOutOfRangeException.ThrowIfNegativeOrZero(threadCount);
        _bridge.RenewCancellation();
        Exports.Check(Exports.stellar_jobsystem_pool_start(Handle, (uint)threadCount));
    }

    /// <inheritdoc />
    /// <remarks>
    /// The threads finish the pieces they run either way; without <paramref name="waitForTasks"/> the method does not
    /// wait for them, and the running jobs are told to stop early through their cancellation token. The queue stays.
    /// </remarks>
    public void Stop(bool waitForTasks = true)
    {
        if (!waitForTasks) _bridge.CancelRunning();
        Exports.Check(Exports.stellar_jobsystem_pool_stop(Handle, waitForTasks ? 1 : 0));
    }

    /// <inheritdoc />
    /// <remarks>The threads are started again with the new count: the pieces they run finish first.</remarks>
    public void Resize(int newThreadCount, bool waitForTasks = true)
    {
        ArgumentOutOfRangeException.ThrowIfNegativeOrZero(newThreadCount);
        if (newThreadCount == ThreadCount) return;

        if (!waitForTasks) _bridge.CancelRunning();
        _bridge.RenewCancellation();
        Exports.Check(Exports.stellar_jobsystem_pool_resize(Handle, (uint)newThreadCount, waitForTasks ? 1 : 0));
    }
}
