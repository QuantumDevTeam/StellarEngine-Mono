using System.Runtime.InteropServices;

using Stellar.Kernel;
using Stellar.Kernel.Interop;

namespace Stellar.JobSystem.Native;

internal static unsafe partial class Exports
{
    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_queue_enqueue(
        nint queue, NativeJobDesc* desc
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_queue_take(
        nint queue,
        delegate* unmanaged[Cdecl]<nint, uint, uint, NativeResult> execute, nint* data, Identifier* key, int* taken
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_queue_clear(
        nint queue
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_queue_get_job_count(
        nint queue, uint* count
    );
}
