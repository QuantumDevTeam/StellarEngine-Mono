// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file Queue/JobQueue.h
/// @brief The ready queue of the contracts.
#pragma once

namespace Stellar::Native::JobSystem::Queue
{
    /// @brief The ready queue of a job system, as the contracts see it: jobs whose dependencies have completed.
    ///
    /// A job enqueued here skips the planner, so its dependencies are not looked at. Safe to call from any thread.
    class STELLAR_JOBSYSTEM_API JobQueue final
            : public Contracts::Queue::IJobQueue
    {
        Ptr<Planning::Planner> _planner;

    public:
        explicit JobQueue(Link<Planning::Planner> planner) noexcept;

        [[nodiscard]] uint32_t GetJobCount() const noexcept override;
        [[nodiscard]] bool IsEmpty() const noexcept override;
        StellarResult Enqueue(Link<Contracts::Job::IJob> job) override;
        Ptr<Contracts::Job::IJob> TryDequeue() override;
        void Clear() override;

        /// @brief Takes out the first job no thread has started that @p which accepts: as TryDequeue(), for the jobs of
        /// one caller (the jobs of one language, say).
        Ptr<Contracts::Job::IJob> TryDequeue(const std::function<bool(Link<const Contracts::Job::IJob>)>& which) const;
    };
}
