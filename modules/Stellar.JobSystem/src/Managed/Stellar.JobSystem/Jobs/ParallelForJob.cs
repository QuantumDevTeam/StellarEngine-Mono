using Stellar.Kernel;
using Stellar.Kernel.JobSystem;

namespace Stellar.JobSystem.Jobs;

/// <summary>
/// A job over the indices [0, <see cref="Count"/>) made of a delegate: the system cuts it into pieces of
/// <see cref="Grain"/> indices and runs the pieces on several threads at once.
/// </summary>
/// <remarks>
/// <para>Indices run in no particular order and on any thread: the delegate touches only what belongs to its index,
/// or locks.</para>
/// <para>An exception fails the whole job: pieces not started yet are skipped.</para>
/// </remarks>
/// <example>
/// <code>
/// var narrowPhase = new ParallelForJob(pairs.Length, (index, _) => Collide(pairs[index])) { Grain = 64 };
/// </code>
/// </example>
/// <param name="count">The number of indices.</param>
/// <param name="action">What one index does.</param>
public sealed class ParallelForJob(int count, Action<int, IJobContext> action)
    : IJob
{
    private readonly Action<int, IJobContext> _action = action ?? throw new ArgumentNullException(nameof(action));

    /// <inheritdoc />
    public Identifier UID { get; init; } = Identifier.New();

    /// <inheritdoc />
    public int Priority { get; init; }

    /// <inheritdoc />
    public IReadOnlyList<Identifier> Dependencies { get; init; } = [];

    /// <inheritdoc />
    /// <remarks>Zero completes the job at once.</remarks>
    public int Count { get; } = count >= 0
        ? count
        : throw new ArgumentOutOfRangeException(nameof(count), "A range has 0 indices or more");

    /// <inheritdoc />
    /// <remarks>1 by default.</remarks>
    public int Grain { get; init; } = 1;

    /// <inheritdoc />
    public void Execute(IJobContext context, int begin, int end)
    {
        for (int index = begin; index < end; index++)
            _action(index, context);
    }
}
