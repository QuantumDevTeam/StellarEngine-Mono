// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file Scheduler/JobScheduler.h
/// @brief The planner of the contracts.
#pragma once

namespace Stellar::Native::JobSystem::Scheduler
{
    /// @brief Plans jobs by their dependencies and hands the ready ones to the threads of its pool.
    ///
    /// Autonomous: a job runs as soon as its dependencies have completed, nobody starts it. A thread that waits runs
    /// pieces meanwhile, so waiting from inside a job never blocks. Safe to call from any thread.
    class JobScheduler final : public Contracts::Scheduler::IJobScheduler
    {
        Ptr<Planning::Planner> _planner;
        Ptr<Contracts::Threads::IThreadPool> _pool;

        // A thread inside Run() works while the generation is the one it started with: Stop() changes it
        std::atomic<uint64_t> _runGeneration{0};
        std::atomic<uint32_t> _runners{0};

    public:
        JobScheduler(Link<Planning::Planner> planner, Link<Contracts::Threads::IThreadPool> pool) noexcept;

        /// @brief Whether the threads of the pool, or a thread inside Run(), take jobs.
        [[nodiscard]] bool IsRunning() const noexcept override;

        StellarResult Schedule(Link<Contracts::Job::IJob> job) override;
        StellarResult Schedule(std::span<const Ptr<Contracts::Job::IJob>> jobs) override;
        [[nodiscard]] Contracts::JobState GetState(Link<const StellarUid> job) const override;

        /// @brief The calling thread works until Stop(); a restart of the pool does not stop it.
        void Run() override;

        /// @brief Stops the threads of the pool and the threads inside Run().
        void Stop() override;

        bool WaitForCompletion(double seconds) override;
        bool WaitFor(Link<const StellarUid> job, double seconds) override;
        void Reset() override;
    };
}
