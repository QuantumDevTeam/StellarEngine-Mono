using Stellar.Kernel.FailureSystem;
using Stellar.Kernel.JobSystem;
using Stellar.Kernel.Quantization;

namespace Stellar.JobSystem.Jobs;

/// <summary>
/// Reports what went wrong with jobs to the failure system: failed jobs, jobs cancelled because of them, and handlers of
/// <see cref="IJobSystem.Ended"/> that threw. A cancel asked for (a reset, a clear, a take) is no failure.
/// </summary>
internal sealed class JobFailures
    : IDisposable
{
    // Failures, and cancellations caused by them
    private const JobCancelReasons Unwanted = JobCancelReasons.DependencyFailed
                                              | JobCancelReasons.DependencyCancelled
                                              | JobCancelReasons.UnknownDependency;

    /// <summary>
    /// Creates the reporter.
    /// </summary>
    /// <param name="sender">The job system.</param>
    /// <param name="failures">Where to report; a catcher of its own if <c>null</c>.</param>
    public JobFailures(IQuantumObject sender, IFailureSystem? failures)
    {
        Catcher = failures is null
            ? new Catcher(JobSystem.FailureKind, sender: sender) { Keeps = 64 }
            : new Catcher(failures, JobSystem.FailureKind, sender: sender) { Keeps = 64 };
    }

    /// <summary>
    /// Gets the catcher failed and cancelled jobs are reported to; it keeps the last 64.
    /// </summary>
    public Catcher Catcher { get; }

    /// <summary>
    /// Reports the end of a job, if it went wrong.
    /// </summary>
    public void Report(in JobState state)
    {
        try
        {
            if (state.Status == JobStatus.Failed)
            {
                if (state.Exception is { } exception) Catcher.Report(exception, $"job {state.Job}");
                else Catcher.Report(state.Describe());
            }
            else if (state.Status == JobStatus.Cancelled && (state.CancelReasons & Unwanted) != 0)
            {
                Catcher.Report(state.Describe(), FailureLevel.Warning);
            }
        }
        catch
        {
            // A reaction that stops execution: the job has stopped already, and a worker thread has no caller
        }
    }

    /// <summary>
    /// Reports a handler of <see cref="IJobSystem.Ended"/> that threw.
    /// </summary>
    public void ReportHandler(Exception exception)
    {
        try
        {
            Catcher.Report(exception, $"a handler of {nameof(IJobSystem)}.{nameof(IJobSystem.Ended)}");
        }
        catch
        {
            // The reaction of the failure system may be to stop: the handler has stopped already
        }
    }

    /// <inheritdoc />
    public void Dispose()
    {
        Catcher.Dispose();
    }
}
