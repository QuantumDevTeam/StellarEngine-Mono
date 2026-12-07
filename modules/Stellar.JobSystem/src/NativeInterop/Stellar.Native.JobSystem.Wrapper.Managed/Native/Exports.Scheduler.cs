using System.Runtime.InteropServices;

using Stellar.Kernel;
using Stellar.Kernel.Interop;

namespace Stellar.JobSystem.Native;

internal static unsafe partial class Exports
{
    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_scheduler_schedule(
        nint scheduler, NativeJobDesc* desc
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_scheduler_get_state(
        nint scheduler, Identifier* key, NativeJobResult* state
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_scheduler_is_running(
        nint scheduler, int* running
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_scheduler_run(
        nint scheduler
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_scheduler_stop(
        nint scheduler
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_scheduler_wait_for_completion(
        nint scheduler, double seconds, int* done
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_scheduler_wait_for(
        nint scheduler, Identifier* key, double seconds, int* done
    );

    [LibraryImport(Library)]
    internal static partial NativeResult stellar_jobsystem_scheduler_reset(
        nint scheduler
    );
}
