// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "pch.h"
#include "Jobs/JobContext.h"

namespace Stellar::Native::JobSystem::Jobs
{
    JobContext::JobContext(
        Link<Contracts::Job::IJob> job,
        Ptr<Contracts::Scheduler::IJobScheduler> scheduler,
        Link<const std::atomic<uint64_t>> cancellations
    ) noexcept : _job(job),
                 _scheduler(scheduler),
                 _cancellations(cancellations),
                 _seen(cancellations.load(std::memory_order_acquire)) {}

    Link<Contracts::Job::IJob> JobContext::GetJob() const noexcept { return *_job; }
    Ptr<Contracts::Scheduler::IJobScheduler> JobContext::GetScheduler() const noexcept { return _scheduler; }

    bool JobContext::IsCancellationRequested() const noexcept
    {
        return _cancellations->load(std::memory_order_acquire) != _seen;
    }
}
