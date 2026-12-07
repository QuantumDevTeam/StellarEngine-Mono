// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file include/JobSystem/jobsystem.h
/// @brief Header of Stellar.Native.JobSystem: what its public classes need from outside, its macros and the forward
/// declarations of its classes. Include it after Kernel/kernel.h; the classes come with JobSystem/jobsystem_interop.h.
///
/// The classes, in the order a job goes through them:
///
///     JobScheduler ──► Planner ──► JobGraph ──(dependencies done)──► ReadyQueue ──(batch)──► WorkerThread ──► JobGraph
///                                     │                                                                         │
///                                     └──────────── a failed or cancelled job cancels its dependents ◄──────────┘
///
/// - Jobs/      what is planned: a job described by the C ABI (AbiJob), what a job gets while it runs (JobContext);
/// - Planning/  the jobs that have not ended (JobGraph), the ended ones remembered (JobHistory), and the lock over
///              them all (Planner);
/// - Queue/     the ready jobs by priority (ReadyQueue), a piece of a job (Piece), the ready queue of the contracts
///              (JobQueue);
/// - Scheduler/ the planner of the contracts (JobScheduler);
/// - Threads/   the worker threads (WorkerThread, ThreadPool);
/// - System/    the job system that owns them all (JobSystem).
///
/// Every public class implements a contract of the native kernel (Kernel/jobs_contracts.h).
#pragma once
// ReSharper disable CppUnusedIncludeDirective

#include <functional>
#include <memory>
#include <span>
#include <vector>

// custom directives
#include "include/JobSystem/macro.h"
#include "JobSystem/Types.h" // the contracts of the native kernel, declared

/// @brief The native part of Stellar.JobSystem.
namespace Stellar::Native::JobSystem
{
    /// @brief The contracts of the native kernel this module implements.
    // ReSharper disable once CppRedundantQualifier
    namespace Contracts = ::Stellar::Native::Kernel::JobSystem;

    namespace Jobs
    {
        class AbiJob;
        class JobContext;
        struct KeyHash;
        struct KeyEqual;
    }

    namespace Planning
    {
        struct JobRecord;
        struct JobEnd;
        class JobHistory;
        class JobGraph;
        class Planner;
    }

    namespace Queue
    {
        struct Piece;
        class ReadyQueue;
        class JobQueue;
    }

    namespace Scheduler
    {
        class JobScheduler;
    }

    namespace Threads
    {
        class WorkerThread;
        class ThreadPool;
    }

    namespace System
    {
        struct JobSystemOptions;
        class JobSystem;
    }
}
