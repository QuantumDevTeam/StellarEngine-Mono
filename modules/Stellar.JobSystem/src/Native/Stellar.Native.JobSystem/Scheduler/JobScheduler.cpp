// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "pch.h"
#include "Scheduler/JobScheduler.h"

#include "Planning/Planner.h"

namespace Stellar::Native::JobSystem::Scheduler
{
    JobScheduler::JobScheduler(
        Link<Planning::Planner> planner,
        Link<Contracts::Threads::IThreadPool> pool
    ) noexcept : _planner(planner),
                 _pool(pool) {}

    bool JobScheduler::IsRunning() const noexcept
    {
        return _pool->GetThreadCount() > 0 || _runners.load(std::memory_order_acquire) > 0;
    }

    StellarResult JobScheduler::Schedule(Link<Contracts::Job::IJob> job)
    {
        return _planner->Submit(job, true);
    }

    StellarResult JobScheduler::Schedule(std::span<const Ptr<Contracts::Job::IJob>> jobs)
    {
        for (const Ptr job : jobs)
        {
            if (!job) return STELLAR_RESULT_INVALID_ARGUMENT;
            if (const StellarResult result = Schedule(*job); result != STELLAR_RESULT_OK) return result;
        }
        return STELLAR_RESULT_OK;
    }

    Contracts::JobState JobScheduler::GetState(Link<const StellarUid> job) const
    {
        return _planner->GetState(job);
    }

    void JobScheduler::Run()
    {
        const uint64_t generation = _runGeneration.load(std::memory_order_acquire);
        _runners.fetch_add(1, std::memory_order_acq_rel);

        _planner->Work([this, generation]
        {
            return _runGeneration.load(std::memory_order_acquire) != generation;
        });

        _runners.fetch_sub(1, std::memory_order_acq_rel);
    }

    void JobScheduler::Stop()
    {
        _runGeneration.fetch_add(1, std::memory_order_acq_rel);
        _planner->WakeAll();
        _pool->Stop(true);
    }

    bool JobScheduler::WaitForCompletion(double seconds)
    {
        return _planner->WaitForAll(seconds);
    }

    bool JobScheduler::WaitFor(Link<const StellarUid> job, double seconds)
    {
        return _planner->WaitFor(job, seconds);
    }

    void JobScheduler::Reset()
    {
        _planner->RequestCancel();
        _planner->Reset();
        Stop();
    }
}
