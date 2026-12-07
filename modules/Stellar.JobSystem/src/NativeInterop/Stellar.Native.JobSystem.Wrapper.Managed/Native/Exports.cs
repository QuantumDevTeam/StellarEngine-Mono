using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

using Stellar.Kernel.Interop;
using Stellar.Kernel.Versioning;

[assembly: DisableRuntimeMarshalling]

namespace Stellar.JobSystem.Native;

/// <summary>
/// The exports of Stellar.Native.JobSystem.Wrapper.PInvoke: one file per class, like its headers (include/PInvoke).
/// </summary>
/// <remarks>
/// Only blittable types cross the boundary, so no marshalling happens. The conventions are those of every flat export
/// (<see cref="NativeExports"/>), with the last error of this library.
/// </remarks>
internal static unsafe partial class Exports
{
    private const string Library = "Stellar.Native.JobSystem.Wrapper.PInvoke";

    // Library

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_get_abi_version(
        ContractVersion* version
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_get_last_error(
        byte* buffer, nuint capacity, nuint* required
    );

    private static readonly NativeExports.TextReader LastError = stellar_jobsystem_get_last_error;

    /// <summary>Throws if a call failed.</summary>
    internal static void Check(NativeResult result)
    {
        NativeExports.Check(result, LastError);
    }

    /// <summary>Throws if a call failed, or reads its yes/no answer.</summary>
    internal static bool Ask(NativeResult result, int answer)
    {
        return NativeExports.Ask(result, answer, LastError);
    }
}
