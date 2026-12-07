// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file Planning/JobRecord.h
/// @brief A job inside the planner, and the news of its end.
#pragma once

#include <atomic>
#include <string>
#include <vector>

namespace Stellar::Native::JobSystem::Planning
{
    /// @brief A job inside the planner: from the moment it is given until it has ended and no job waits on it.
    ///
    /// What the job says of itself (key, priority, parts) is read once, when it is given. Every field but Failed is
    /// guarded by the lock of the Planner.
    struct JobRecord
    {
        explicit JobRecord(Link<Contracts::Job::IJob> job) noexcept;

        JobRecord(const JobRecord&) = delete;
        JobRecord& operator=(const JobRecord&) = delete;

        /// @brief The job; never touched after it was told it ended.
        Ptr<Contracts::Job::IJob> Job;

        StellarUid Key;
        int32_t Priority;
        uint32_t Count;
        uint32_t Grain;

        /// @brief Whether the job is told it ended; not when it was taken out of the queue.
        bool TellEnd = true;

        /// @brief Parts handed out to threads, and parts that have run (or were skipped after a failure).
        uint32_t NextPart = 0;
        uint32_t DoneParts = 0;

        /// @brief Jobs it waits for that have not ended. Each of them has this one in its Dependents, so the record is
        /// deleted only when this is zero: an ended job still waited on is kept until the last one lets it go.
        uint32_t WaitingFor = 0;
        std::vector<JobRecord*> Dependents;

        Contracts::JobStatus Status = Contracts::JobStatus::Waiting;
        Contracts::JobCancelReasons CancelReasons = Contracts::JobCancelReasons::None;
        StellarUid Cause{};
        StellarResult Code = STELLAR_RESULT_OK;
        std::string Message;

        /// @brief Read by the threads that run pieces, without the lock: the rest of a failed job is skipped.
        std::atomic<bool> Failed{false};

        [[nodiscard]] bool HasKey() const noexcept;
        [[nodiscard]] bool HasEnded() const noexcept;
        [[nodiscard]] Contracts::JobState GetState() const noexcept;
    };

    /// @brief The news that a job ended, told to it once the lock is released.
    struct JobEnd
    {
        Ptr<Contracts::Job::IJob> Job;
        Contracts::JobState State;
        std::string Message;
    };

    /// @brief The ends gathered under the lock, told after it.
    using JobEnds = std::vector<JobEnd>;
}
