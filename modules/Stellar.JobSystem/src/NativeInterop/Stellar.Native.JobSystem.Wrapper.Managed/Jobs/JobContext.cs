using Stellar.Kernel.JobSystem;
using Stellar.Kernel.Quantization;

namespace Stellar.JobSystem.Jobs;

/// <summary>
/// What a job gets while it runs: itself, the scheduler that runs it, and a token that asks it to stop early.
/// </summary>
internal sealed class JobContext(IJob job, IQuantumObject? sender, CancellationToken cancellationToken)
    : IJobContext
{
    /// <inheritdoc />
    public IQuantumObject? Sender { get; } = sender;

    /// <inheritdoc />
    public IJob Job { get; } = job;

    /// <inheritdoc />
    public CancellationToken CancellationToken { get; } = cancellationToken;
}
