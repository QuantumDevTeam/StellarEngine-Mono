# Stellar.JobSystem

job system of the engine: a pool of worker threads, a ready queue and a planner of dependencies

|            |                                    |
|------------|------------------------------------|
| Level      | `CoreModule`                       |
| Descriptor | `Stellar.JobSystem.stellar.module` |

## Layout

```
Stellar.JobSystem/
├── Stellar.JobSystem.stellar.module   what the engine knows about the module
├── src/Managed/Stellar.JobSystem/     the C# project
├── src/Native/                   the native part: the classes of the job system, by folder
├── src/NativeInterop/            its wrapper: flat exports (Wrapper.PInvoke) and C# classes over them (Wrapper.Managed)
├── tests/                        test projects
├── Branding/Logo.svg             the icon of the module: a placeholder, replace it with your own
└── Docs/                         the documentation site of the module (docfx.json, published by .github/workflows/docs.yml)
```

## How it works

```
Schedule(job) ──► planner ──(dependencies completed)──► ready queue ──(batch of pieces)──► worker thread
                    ▲                                                                          │
                    └────────── a failed job cancels the jobs that depend on it ◄──────────────┘
```

- The core is native (`src/Native/Stellar.Native.JobSystem`), so C# and C++ jobs share the threads and wait for each
  other. Its classes implement the native contracts of the Kernel (`Kernel/jobs_contracts.h`): `JobScheduler`,
  `JobQueue`, `ThreadPool` and `WorkerThread` over one `Planner` (the lock over `JobGraph`, `ReadyQueue` and
  `JobHistory`), all owned by `JobSystem : IJobSystem`.
- C# reaches them through the wrapper (`src/NativeInterop`): `JobSystem : IJobSystem` with its parts
  `JobScheduler : IJobScheduler`, `JobThreadPool : IThreadPool`, `JobQueue : IJobQueue`. The module publishes the system
  as `IJobSystem`, one service; the parts are reached through it.
- The system is autonomous: its threads wait for work beside the main loop, and a scheduled job runs as soon as the
  jobs it depends on (`IJob.Dependencies`) have completed.
- One kind of job: every `IJob` is a range of parts (`Count`, `Grain`); `Job` has one part, `ParallelForJob` many, run
  on several threads in pieces of `Grain`.
- A thread that waits (`WaitForCompletion`, `WaitFor`) runs jobs meanwhile, so waiting inside a job never blocks.
- A job ends `Completed`, `Failed` or `Cancelled`. A cancelled one tells why (`JobCancelReasons` flags) and because of
  which
  job (`Cause`): C depends on B, B on A, A failed → C is `DependencyCancelled | DependencyFailed`, cause A.
- Settings (the module's own, `Stellar.JobSystem.stellar.project`; a game sets `Stellar.JobSystem:Threads`): `Threads`,
  `Batch`, `History`.

## Working on it

```bash
stellar modules build Stellar.JobSystem --tests
```

A dependency on another module goes into `Dependencies` of the descriptor, then `stellar modules sync`: the
project gets the reference by itself.
