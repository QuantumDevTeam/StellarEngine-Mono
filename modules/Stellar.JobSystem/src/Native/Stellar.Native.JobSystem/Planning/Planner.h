// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file Planning/Planner.h
/// @brief The lock over the jobs: what every thread of the job system goes through.
#pragma once

#include "Planning/JobGraph.h"
#include "Planning/JobHistory.h"
#include "Queue/Piece.h"
#include "Queue/ReadyQueue.h"

namespace Stellar::Native::JobSystem::Planning
{
    /// @brief The jobs of one job system, safe to reach from any thread: the graph, the ready queue and the history
    /// under one mutex. Jobs run outside it.
    ///
    /// The contract classes (JobScheduler, JobQueue, ThreadPool) are roles over one Planner: each asks it for what its
    /// contract promises. Simple first: a lock-free queue can replace the mutex later without changing them.
    class Planner final
    {
        mutable std::mutex _mutex;
        std::condition_variable _workAvailable; // the queue got work, or a thread must stop
        std::condition_variable _jobEnded;      // some job ended and was told

        uint32_t _batch;
        Ptr<Contracts::Scheduler::IJobScheduler> _scheduler;
        std::atomic<uint64_t> _cancellations{0};

        JobHistory _history;
        Queue::ReadyQueue _ready;
        JobGraph _graph;

        uint32_t _notifying = 0; // ended jobs not told yet
        uint32_t _working = 0;   // threads inside Work()

        // ---- Outside the lock ----

        void Ended(Link<JobEnds> ended);
        void Notify(Link<JobEnds> ended);
        void RunBatch(Link<std::vector<Queue::Piece>> pieces);

        // ---- Inside the lock ----

        bool WaitUntil(const std::function<bool()>& done, double seconds);

    public:
        explicit Planner(Link<const System::JobSystemOptions> options);

        /// @brief Cancels every job left (JobCancelReasons::Reset): no thread may run a piece any more.
        ~Planner();

        Planner(const Planner&) = delete;
        Planner& operator=(const Planner&) = delete;

        /// @brief Tells the contexts of the jobs which scheduler runs them.
        void SetScheduler(Ptr<Contracts::Scheduler::IJobScheduler> scheduler) noexcept;

        // ---- Jobs ----

        /// @brief Gives a job: it runs once its dependencies have completed.
        /// @param job The job; it belongs to its caller and must outlive its end (IJob::OnEnded is the last call the
        /// planner makes on it). Its key, priority and range are read now, once.
        /// @param planned False for a job put straight into the queue: its dependencies are not looked at.
        StellarResult Submit(Link<Contracts::Job::IJob> job, bool planned);

        /// @brief Returns the state of a job, live or remembered; JobStatus::Unknown otherwise.
        [[nodiscard]] Contracts::JobState GetState(Link<const StellarUid> key) const;

        /// @brief Takes the first ready job no piece of which has started and that @p which accepts (see JobGraph).
        Ptr<Contracts::Job::IJob> Take(const std::function<bool(Link<const Contracts::Job::IJob>)>& which);

        /// @brief Cancels every ready job no piece of which has started (JobCancelReasons::Cleared).
        void Clear();

        /// @brief Cancels every job no piece of which has started (JobCancelReasons::Reset) and forgets the ended
        /// ones. Running jobs finish.
        void Reset();

        [[nodiscard]] uint32_t GetPendingCount() const;
        [[nodiscard]] uint32_t GetReadyCount() const;

        // ---- Threads ----

        /// @brief The calling thread runs batches of pieces until @p stopRequested says so; it sleeps while the queue
        /// is empty. @p stopRequested is read under the lock: after setting what it reads, call WakeAll().
        void Work(const std::function<bool()>& stopRequested);

        /// @brief Wakes every thread in Work(), so it reads its stop request again.
        void WakeAll();

        /// @brief Waits until no job is left and every ended job has been told, running pieces meanwhile.
        /// @param seconds Infinity (or less than 0) waits for ever.
        bool WaitForAll(double seconds);

        /// @brief Waits until the job with this key has ended and has been told, running pieces meanwhile.
        bool WaitFor(Link<const StellarUid> key, double seconds);

        /// @brief Asks the running jobs to stop early (IJobContext::IsCancellationRequested).
        void RequestCancel() noexcept;
    };
}
