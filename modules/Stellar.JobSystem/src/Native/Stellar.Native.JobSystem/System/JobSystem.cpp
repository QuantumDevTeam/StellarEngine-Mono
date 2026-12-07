// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "pch.h"
#include "System/JobSystem.h"

#include "Planning/Planner.h"
#include "Queue/JobQueue.h"
#include "Scheduler/JobScheduler.h"
#include "Threads/ThreadPool.h"

namespace Stellar::Native::JobSystem::System
{
    JobSystem::JobSystem(Link<const JobSystemOptions> options) :
        _planner(std::make_unique<Planning::Planner>(options)),
        _queue(std::make_unique<Queue::JobQueue>(*_planner)),
        _pool(std::make_unique<Threads::ThreadPool>(*_planner, *_queue)),
        _scheduler(std::make_unique<Scheduler::JobScheduler>(*_planner, *_pool))
    {
        _planner->SetScheduler(_scheduler.get());
    }

    JobSystem::~JobSystem()
    {
        // The threads first: the planner then cancels what is left, with no piece running
        _scheduler->Stop();
        _planner->SetScheduler(nullptr);
    }

    Link<Contracts::Scheduler::IJobScheduler> JobSystem::GetScheduler() noexcept
    {
        return *_scheduler;
    }

    Link<Contracts::Threads::IThreadPool> JobSystem::GetPool() noexcept
    {
        return *_pool;
    }

    uint32_t JobSystem::GetPendingCount() const noexcept
    {
        return _planner->GetPendingCount();
    }

    Link<Queue::JobQueue> JobSystem::GetQueue() const noexcept
    {
        return *_queue;
    }
}
