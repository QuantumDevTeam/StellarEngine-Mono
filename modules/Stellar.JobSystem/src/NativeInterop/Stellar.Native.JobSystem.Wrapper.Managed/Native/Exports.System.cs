using System.Runtime.InteropServices;

using Stellar.Kernel.Interop;

namespace Stellar.JobSystem.Native;

internal static unsafe partial class Exports
{
    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_create(
        NativeJobSystemDesc* desc, nint* system
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_destroy(
        nint system
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_get_scheduler(
        nint system, nint* scheduler
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_get_queue(
        nint system, nint* queue
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_get_pool(
        nint system, nint* pool
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_get_pending_count(
        nint system, uint* count
    );
}
