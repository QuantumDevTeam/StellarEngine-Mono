// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file Exports/Exports.h
/// @brief What every file of the exports needs: the native core and its conventions of flat exports, the native
/// part of the module, the declarations.
#pragma once
// ReSharper disable CppUnusedIncludeDirective

#include "include/Kernel/kernel.h"
#include "include/Core/core.h"
#include "include/Core/core_interop.h"
#include "include/JobSystem/jobsystem.h"
#include "include/JobSystem/jobsystem_interop.h"
#include "include/PInvoke/exports.h"

namespace Stellar::Native::JobSystem::Exports
{
    [[nodiscard]] inline Link<System::JobSystem> SystemOf(
        Ptr<StellarJobSystem> system) noexcept
    {
        return *reinterpret_cast<System::JobSystem*>(system.get());
    }

    [[nodiscard]] inline Link<Contracts::Scheduler::IJobScheduler> SchedulerOf(
        Ptr<StellarJobScheduler> scheduler) noexcept
    {
        return *reinterpret_cast<Contracts::Scheduler::IJobScheduler*>(scheduler.get());
    }

    [[nodiscard]] inline Link<Queue::JobQueue> QueueOf(
        Ptr<StellarJobQueue> queue) noexcept
    {
        return *reinterpret_cast<Queue::JobQueue*>(queue.get());
    }

    [[nodiscard]] inline Link<Contracts::Threads::IThreadPool> PoolOf(
        Ptr<StellarJobThreadPool> pool) noexcept
    {
        return *reinterpret_cast<Contracts::Threads::IThreadPool*>(pool.get());
    }

    /// @brief Gives a job described by the ABI through @p give. Once given, the job frees itself when it ends.
    template <typename F>
    [[nodiscard]] StellarResult Give(Ptr<const StellarJobDesc> desc, F&& give) noexcept
    {
        STELLAR_REQUIRE(desc)
        if (desc->size < sizeof(StellarJobDesc)) return STELLAR_RESULT_VERSION_MISMATCH;

        STELLAR_REQUIRE(desc->count == 0 || desc->execute != nullptr)
        STELLAR_REQUIRE(desc->dependencyCount == 0 || desc->dependencies != nullptr)

        return Core::Failures::Guard([&]
        {
            auto job = std::make_unique<Jobs::AbiJob>(*desc);
            const StellarResult result = give(static_cast<Contracts::Job::IJob&>(*job));
            // Given: the job is the planner's now, and may even have ended and freed itself already
            if (result == STELLAR_RESULT_OK) (void)job.release();
            return result;
        });
    }

    /// @brief The state of a job as the ABI tells it; the message stays empty.
    [[nodiscard]] inline StellarJobResult ToAbi(Link<const Contracts::JobState> state) noexcept
    {
        return {
            .key = state.Job,
            .status = static_cast<int32_t>(state.Status),
            .cancelReasons = static_cast<uint32_t>(state.CancelReasons),
            .cause = state.Cause,
            .code = state.Code,
            .reserved = 0,
            .message = {}
        };
    }
}
