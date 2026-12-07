// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "pch.h"
#include "Jobs/AbiJob.h"

namespace Stellar::Native::JobSystem::Jobs
{
    AbiJob::AbiJob(Link<const StellarJobDesc> desc) :
        _desc(desc)
    {
        if (desc.dependencies != nullptr)
            _dependencies.assign(desc.dependencies, desc.dependencies + desc.dependencyCount);

        // The keys are read now: the caller's array lives only during the call
        _desc.dependencies = nullptr;
        _desc.dependencyCount = 0;
        _desc.grain = desc.grain == 0 ? 1 : desc.grain;
    }

    StellarUid AbiJob::GetUid() const noexcept { return _desc.key; }
    int32_t AbiJob::GetPriority() const noexcept { return _desc.priority; }
    std::span<const StellarUid> AbiJob::GetDependencies() const noexcept { return _dependencies; }
    uint32_t AbiJob::GetCount() const noexcept { return _desc.count; }
    uint32_t AbiJob::GetGrain() const noexcept { return _desc.grain; }

    StellarResult AbiJob::Execute(Link<Contracts::Job::IJobContext> context, uint32_t begin, uint32_t end)
    {
        (void)context;
        return _desc.execute(_desc.data, begin, end);
    }

    void AbiJob::OnEnded(Link<const Contracts::JobState> state, StellarStringView message) noexcept
    {
        if (_desc.finished != nullptr)
        {
            const StellarJobResult result{
                .key = state.Job,
                .status = static_cast<int32_t>(state.Status),
                .cancelReasons = static_cast<uint32_t>(state.CancelReasons),
                .cause = state.Cause,
                .code = state.Code,
                .reserved = 0,
                .message = message,
            };
            _desc.finished(_desc.data, &result);
        }

        // Nobody else holds it, and the system never touches it after this call
        delete this;
    }

    StellarJobExecute AbiJob::GetExecute() const noexcept { return _desc.execute; }

    void* AbiJob::GetData() const noexcept { return _desc.data; }
}
