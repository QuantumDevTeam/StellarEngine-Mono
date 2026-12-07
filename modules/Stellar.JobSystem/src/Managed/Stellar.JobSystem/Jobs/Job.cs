using Stellar.Kernel;
using Stellar.Kernel.JobSystem;

namespace Stellar.JobSystem.Jobs;

/// <summary>
/// A single job made of a delegate: one part, one call.
/// </summary>
/// <example>
/// <code>
/// var load = new Job(_ => LoadLevel());
/// var bake = new Job(_ => BakeLights()) { Dependencies = [load.UID], Priority = 10 };
/// scheduler.Schedule([load, bake]);
/// </code>
/// </example>
/// <param name="action">What the job does.</param>
public sealed class Job(Action<IJobContext> action)
    : IJob
{
    private readonly Action<IJobContext> _action = action ?? throw new ArgumentNullException(nameof(action));

    /// <inheritdoc />
    /// <remarks>A new identifier by default: other jobs depend on it.</remarks>
    public Identifier UID { get; init; } = Identifier.New();

    /// <inheritdoc />
    public int Priority { get; init; }

    /// <inheritdoc />
    public IReadOnlyList<Identifier> Dependencies { get; init; } = [];

    /// <inheritdoc />
    /// <remarks>Always 1.</remarks>
    public int Count => 1;

    /// <inheritdoc />
    /// <remarks>Always 1.</remarks>
    public int Grain => 1;

    /// <inheritdoc />
    public void Execute(IJobContext context, int begin, int end)
    {
        _action(context);
    }
}
