using Stellar.JobSystem.Jobs;
using Stellar.JobSystem.Native;
using Stellar.Kernel;
using Stellar.Kernel.JobSystem;

namespace Stellar.JobSystem;

/// <summary>
/// The planner of a <see cref="JobSystem"/>: jobs given here run as soon as the jobs they depend on have completed,
/// highest priority first, on the threads of <see cref="JobSystem.Pool"/>.
/// </summary>
/// <remarks>
/// <para>
/// Nothing has to be started per job or per frame: the threads wait for work beside the main loop. Dependencies are
/// identifiers (<see cref="IJob.Dependencies"/>) of jobs given before: live ones, or ended ones the system still
/// remembers. A job is planned when it is given, so it can never wait for a job given after it, and the graph has no
/// cycles.
/// </para>
/// <para>A job that fails cancels every job that depends on it: see <see cref="JobState"/> for how they tell why.</para>
/// </remarks>
public sealed unsafe class JobScheduler
    : IJobScheduler
{
    // The thread inside Run of this scheduler, so that disposing from inside a job does not wait for itself
    [ThreadStatic] private static Stack<JobScheduler>? t_running;

    private readonly SystemHandle _system;
    private readonly nint _handle;
    private readonly JobBridge _bridge;
    private int _runners;

    internal JobScheduler(SystemHandle system, nint handle, JobBridge bridge)
    {
        _system = system;
        _handle = handle;
        _bridge = bridge;
    }

    private nint Handle => _system.Of(_handle);

    /// <inheritdoc />
    public bool IsRunning
    {
        get
        {
            int running;
            return Exports.Ask(Exports.stellar_jobsystem_scheduler_is_running(Handle, &running), running);
        }
    }

    /// <inheritdoc />
    public void Schedule(IJob job)
    {
        ArgumentNullException.ThrowIfNull(job);
        // ReSharper disable once ConditionalAccessQualifierIsNonNullableAccordingToAPIContract
        _bridge.Give(job, job.Dependencies?.ToArray() ?? [],
            desc => Exports.stellar_jobsystem_scheduler_schedule(Handle, desc));
    }

    /// <inheritdoc />
    public void Schedule(IEnumerable<IJob> jobs)
    {
        ArgumentNullException.ThrowIfNull(jobs);
        foreach (IJob job in jobs)
            Schedule(job);
    }

    /// <inheritdoc />
    /// <remarks>The calling thread becomes one more worker until <see cref="Stop"/>.</remarks>
    public void Run()
    {
        _bridge.RenewCancellation();
        Interlocked.Increment(ref _runners);
        (t_running ??= new Stack<JobScheduler>()).Push(this);
        try
        {
            Exports.Check(Exports.stellar_jobsystem_scheduler_run(Handle));
        }
        finally
        {
            t_running.Pop();
            Interlocked.Decrement(ref _runners);
        }
    }

    /// <inheritdoc />
    public Task StartAsync()
    {
        Task task = Task.Factory.StartNew(Run,
            CancellationToken.None, TaskCreationOptions.LongRunning,
            TaskScheduler.Default);

        // Nobody awaits a long-running task; log faults so a crash in Run isn't silent.
        _ = task.ContinueWith(
            t => System.Diagnostics.Trace.TraceError("The scheduler stopped: {0}", t.Exception),
            CancellationToken.None,
            TaskContinuationOptions.OnlyOnFaulted | TaskContinuationOptions.ExecuteSynchronously,
            TaskScheduler.Default);

        return task;
    }

    /// <inheritdoc />
    public void Stop()
    {
        Exports.Check(Exports.stellar_jobsystem_scheduler_stop(Handle));
    }

    /// <inheritdoc />
    public JobState GetState(Identifier job)
    {
        NativeJobResult state;
        Exports.Check(Exports.stellar_jobsystem_scheduler_get_state(Handle, &job, &state));
        return new JobState(
            state.Key,
            state.Status,
            state.CancelReasons,
            state.Cause,
            state.Code,
            state.Message);
    }

    /// <inheritdoc />
    public bool WaitFor(Identifier job, double maxTime = double.PositiveInfinity)
    {
        int done;
        return Exports.Ask(Exports.stellar_jobsystem_scheduler_wait_for(Handle, &job, maxTime, &done), done);
    }

    /// <inheritdoc />
    public bool WaitForCompletion(double maxTime = double.PositiveInfinity)
    {
        int done;
        return Exports.Ask(Exports.stellar_jobsystem_scheduler_wait_for_completion(Handle, maxTime, &done), done);
    }

    /// <inheritdoc />
    public void Reset()
    {
        _bridge.CancelRunning();
        Exports.Check(Exports.stellar_jobsystem_scheduler_reset(Handle));
    }

    /// <summary>
    /// Stops every thread and waits until the threads inside <see cref="Run"/> have left it: the native scheduler must
    /// not be freed under them. A thread inside Run that disposes the system is not waited for.
    /// </summary>
    internal void StopAndDrain()
    {
        Stop();
        int self = ReferenceEquals(t_running?.Last(), this) ? 1 : 0;
        if (!SpinWait.SpinUntil(() => Volatile.Read(ref _runners) <= self, TimeSpan.FromSeconds(30)))
            throw new TimeoutException("A problem in stopping the scheduler. Any job(s) can't be stopped.");
    }
}
