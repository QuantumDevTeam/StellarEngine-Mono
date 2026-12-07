using System.Runtime.InteropServices;

using Stellar.Kernel.Interop;

namespace Stellar.JobSystem.Native;

internal static unsafe partial class Exports
{
    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_pool_start(
        nint pool, uint threads
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_pool_stop(
        nint pool, int wait
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_pool_resize(
        nint pool, uint threads, int wait
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_pool_get_thread_count(
        nint pool, uint* count
    );
}
