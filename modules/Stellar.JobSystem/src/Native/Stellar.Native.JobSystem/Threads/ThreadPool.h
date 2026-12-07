// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file Threads/ThreadPool.h
/// @brief The worker threads of a job system.
#pragma once

#include "Threads/WorkerThread.h"

namespace Stellar::Native::JobSystem::Threads
{
    /// @brief The worker threads of a job system, over its ready queue. Safe to call from any thread.
    class ThreadPool final
            : public Contracts::Threads::IThreadPool
    {
        Ptr<Planning::Planner> _planner;
        Ptr<Contracts::Queue::IJobQueue> _queue;

        std::mutex _mutex; // guards the lists: Start and Stop may come from several threads
        std::vector<std::unique_ptr<WorkerThread>> _threads;
        std::vector<std::unique_ptr<WorkerThread>> _retired; // told to stop without waiting
        std::atomic<uint32_t> _count{0};

    public:
        ThreadPool(Link<Planning::Planner> planner, Link<Contracts::Queue::IJobQueue> queue) noexcept;

        /// @brief Stops the threads and waits for them.
        ~ThreadPool() override;

        ThreadPool(const ThreadPool&) = delete;
        ThreadPool& operator=(const ThreadPool&) = delete;

        [[nodiscard]] Ptr<Contracts::Queue::IJobQueue> GetJobQueue() noexcept override;
        [[nodiscard]] uint32_t GetThreadCount() const noexcept override;

        /// @brief Starts @p threads threads; a running pool is stopped first (its running pieces finish).
        StellarResult Start(uint32_t threads) override;

        /// @brief Stops the threads after their current batch; the queue stays.
        /// @param wait Blocks until they have exited. Without it the running jobs are also asked to stop early, and the
        /// threads are joined by the next Start() or Stop(true).
        void Stop(bool wait) override;

        StellarResult Resize(uint32_t threads, bool wait) override;
    };
}
