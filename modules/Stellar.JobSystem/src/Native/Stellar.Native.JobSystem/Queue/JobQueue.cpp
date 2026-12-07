// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "pch.h"
#include "Queue/JobQueue.h"

#include "Planning/Planner.h"

namespace Stellar::Native::JobSystem::Queue
{
    JobQueue::JobQueue(
        Link<Planning::Planner> planner
    ) noexcept : _planner(planner) {}

    uint32_t JobQueue::GetJobCount() const noexcept
    {
        return _planner->GetReadyCount();
    }

    bool JobQueue::IsEmpty() const noexcept
    {
        return GetJobCount() == 0;
    }

    StellarResult JobQueue::Enqueue(Link<Contracts::Job::IJob> job)
    {
        return _planner->Submit(job, false);
    }

    Ptr<Contracts::Job::IJob> JobQueue::TryDequeue()
    {
        return TryDequeue([](Link<const Contracts::Job::IJob>) { return true; });
    }

    void JobQueue::Clear()
    {
        _planner->Clear();
    }

    Ptr<Contracts::Job::IJob> JobQueue::TryDequeue(
        const std::function<bool(Link<const Contracts::Job::IJob>)>& which) const
    {
        return _planner->Take(which);
    }
}
