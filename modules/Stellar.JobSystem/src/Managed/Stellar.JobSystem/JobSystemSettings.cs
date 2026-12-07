using Stellar.Kernel.Settings;

namespace Stellar.JobSystem;

/// <summary>
/// The settings of the job system: the <c>Runtime</c> section of <c>Stellar.JobSystem.stellar.project</c>, baked into the
/// module, or the command line (<c>--stellar:Stellar.JobSystem:Threads=4</c>). Every setting may be missing.
/// </summary>
/// <remarks>A value that cannot be read is told in <see cref="OptionSet.Problems"/> and left at its fallback.</remarks>
public sealed class JobSystemSettings
    : OptionSet
{
    /// <summary>
    /// Gets the number of worker threads; <see cref="JobSystem.DefaultThreadCount"/> by default.
    /// </summary>
    [Option(OptionKind.Positive, Description = "The number of worker threads")]
    public uint Threads { get; } = (uint)JobSystem.DefaultThreadCount;

    /// <summary>
    /// Gets the pieces a thread takes from the queue at once; 0 (the default of the native part) by default.
    /// </summary>
    [Option(Description = "The pieces a thread takes from the queue at once")]
    public uint Batch { get; } = 0;

    /// <summary>
    /// Gets the ended jobs remembered for later dependencies; 0 (the default of the native part) by default.
    /// </summary>
    [Option(Description = "The ended jobs remembered for the jobs that depend on them later")]
    public uint History { get; } = 0;
}
