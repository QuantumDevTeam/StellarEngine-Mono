// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "pch.h"
#include "Planning/JobRecord.h"

#include "Jobs/JobKey.h"

namespace Stellar::Native::JobSystem::Planning
{
    JobRecord::JobRecord(Link<Contracts::Job::IJob> job) noexcept :
        Job(job),
        Key(job.GetUid()),
        Priority(job.GetPriority()),
        Count(job.GetCount()),
        Grain(job.GetGrain() == 0 ? 1 : job.GetGrain()) {}

    bool JobRecord::HasKey() const noexcept
    {
        return !Jobs::IsNullKey(Key);
    }

    bool JobRecord::HasEnded() const noexcept
    {
        return Contracts::HasEnded(Status);
    }

    Contracts::JobState JobRecord::GetState() const noexcept
    {
        return {
            .Job = Key,
            .Status = Status,
            .CancelReasons = CancelReasons,
            .Cause = Cause,
            .Code = Code
        };
    }
}
