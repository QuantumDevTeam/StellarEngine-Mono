// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file Jobs/JobContext.h
/// @brief What a job gets while it runs.
#pragma once

namespace Stellar::Native::JobSystem::Jobs
{
    /// @brief What a job gets while it runs: itself, the scheduler, and whether it is asked to stop early.
    ///
    /// A request to stop is a new value of a counter of the planner: the context remembers the one it was made with.
    class JobContext final
            : public Contracts::Job::IJobContext
    {
        Ptr<Contracts::Job::IJob> _job;
        Ptr<Contracts::Scheduler::IJobScheduler> _scheduler;
        Ptr<const std::atomic<uint64_t>> _cancellations;

        uint64_t _seen;

    public:
        JobContext(Link<Contracts::Job::IJob> job,
                   Ptr<Contracts::Scheduler::IJobScheduler> scheduler,
                   Link<const std::atomic<uint64_t>> cancellations) noexcept;

        [[nodiscard]] Link<Contracts::Job::IJob> GetJob() const noexcept override;
        [[nodiscard]] Ptr<Contracts::Scheduler::IJobScheduler> GetScheduler() const noexcept override;

        [[nodiscard]] bool IsCancellationRequested() const noexcept override;
    };
}
