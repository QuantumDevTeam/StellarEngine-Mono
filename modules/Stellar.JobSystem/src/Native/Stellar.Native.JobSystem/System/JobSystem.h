// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file System/JobSystem.h
/// @brief The job system of an engine: it owns the planner, the queue, the threads and the scheduler.
#pragma once

#include "System/JobSystemOptions.h"

namespace Stellar::Native::JobSystem::System
{
    /// @brief The job system of an engine: worker threads, a ready queue and a planner of dependencies.
    ///
    /// Every system is an instance: an engine makes its own, nothing is global. The parts are reached through the
    /// contracts (GetScheduler(), GetPool()); the queue also through its class, for the wrappers (GetQueue()).
    ///
    /// The header pulls in no threading header: the parts are behind pointers, so C++/CLI may include it.
    class STELLAR_JOBSYSTEM_API JobSystem final
            : public Contracts::System::IJobSystem
    {
        // In this order: each part is made after, and freed before, the parts it points to
        std::unique_ptr<Planning::Planner> _planner;
        std::unique_ptr<Queue::JobQueue> _queue;
        std::unique_ptr<Threads::ThreadPool> _pool;
        std::unique_ptr<Scheduler::JobScheduler> _scheduler;

    public:
        explicit JobSystem(Link<const JobSystemOptions> options = {});

        /// @brief Stops the threads (running pieces finish) and cancels every job left (JobCancelReasons::Reset).
        ~JobSystem() override;

        JobSystem(const JobSystem&) = delete;
        JobSystem& operator=(const JobSystem&) = delete;

        [[nodiscard]] Link<Contracts::Scheduler::IJobScheduler> GetScheduler() noexcept override;
        [[nodiscard]] Link<Contracts::Threads::IThreadPool> GetPool() noexcept override;
        [[nodiscard]] uint32_t GetPendingCount() const noexcept override;

        /// @brief Returns the ready queue (also GetPool().GetJobQueue()).
        [[nodiscard]] Link<Queue::JobQueue> GetQueue() const noexcept;
    };
}
