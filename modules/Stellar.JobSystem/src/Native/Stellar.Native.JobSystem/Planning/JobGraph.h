// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file Planning/JobGraph.h
/// @brief The jobs that have not ended, linked by their dependencies.
#pragma once

#include "Jobs/JobKey.h"
#include "Planning/JobRecord.h"

namespace Stellar::Native::JobSystem::Planning
{
    /// @brief The jobs that have not ended, by key, each with the jobs that wait for it. Not thread-safe: the Planner
    /// locks.
    ///
    /// A job is ready when the count of jobs it waits for falls to zero: it goes into the ready queue. A job that ends
    /// is remembered in the history, and tells its dependents: a completed one makes them ready, a failed or cancelled
    /// one cancels them (they take over its reasons and its cause, so the end of a chain tells how it started).
    ///
    /// Every call that may end jobs adds them to @c ended: they are told once the lock is released.
    class JobGraph final
    {
        // What the dependencies of a job say before it is linked: a job that cannot run is never linked at all
        struct Verdict
        {
            std::vector<JobRecord*> Live;
            Contracts::JobCancelReasons Reasons = Contracts::JobCancelReasons::None;
            StellarUid Cause{};
        };

        Link<JobHistory> _history;
        Link<Queue::ReadyQueue> _ready;

        std::unordered_map<JobRecord*, std::unique_ptr<JobRecord>> _records;
        std::unordered_map<StellarUid, JobRecord*, Jobs::KeyHash, Jobs::KeyEqual> _byKey;
        uint32_t _pending = 0;

        [[nodiscard]] Verdict Judge(std::span<const StellarUid> dependencies) const;
        void Cancel(Link<JobRecord> record,
                    Contracts::JobCancelReasons reasons,
                    Link<const StellarUid> cause,
                    Link<JobEnds> ended);
        void ReleaseIfDone(Link<JobRecord> record);
        void End(Link<JobRecord> record, Link<JobEnds> ended);
        void MakeReady(Link<JobRecord> record, Link<JobEnds> ended);

    public:
        JobGraph(Link<JobHistory> history, Link<Queue::ReadyQueue> ready) noexcept;

        JobGraph(const JobGraph&) = delete;
        JobGraph& operator=(const JobGraph&) = delete;

        /// @brief Adds a job. A dependency that failed, was cancelled or is unknown cancels it at once.
        /// @param job The job; it is read now (key, priority, range, dependencies) and pointed at until it ends.
        /// @param planned False for a job put straight into the queue: its dependencies are not looked at.
        /// @param ended Receives the jobs that ended during the call (the job itself, when cancelled at once, and what
        /// a job of no parts completes): the Planner tells them once the lock is released.
        /// @return STELLAR_RESULT_ALREADY_EXISTS if a job with the same key has not ended.
        StellarResult Add(Link<Contracts::Job::IJob> job, bool planned, Link<JobEnds> ended);

        /// @brief Counts a piece that has run; the job ends with its last piece.
        void PieceDone(Link<Queue::Piece> piece, Link<JobEnds> ended);

        /// @brief Takes the first ready job no piece of which has started and that @p which accepts: it is cancelled
        /// (JobCancelReasons::Taken) without being told, and its dependents are cancelled.
        /// @return The job, or null when there is none.
        Ptr<Contracts::Job::IJob> Take(const std::function<bool(Link<const Contracts::Job::IJob>)>& which,
                                       Link<JobEnds> ended);

        /// @brief Cancels every job that has not ended and that @p which accepts, and their dependents.
        void CancelWhere(const std::function<bool(Link<const JobRecord>)>& which,
                         Contracts::JobCancelReasons reason,
                         Link<JobEnds> ended);

        /// @brief Returns the job with this key that has not ended; null otherwise.
        [[nodiscard]] Ptr<const JobRecord> Find(Link<const StellarUid> key) const noexcept;

        /// @brief Returns the number of jobs that have not ended.
        [[nodiscard]] uint32_t GetPendingCount() const noexcept;
    };
}
