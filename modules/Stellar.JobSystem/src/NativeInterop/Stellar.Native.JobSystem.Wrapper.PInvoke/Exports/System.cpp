// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

#include "Exports/Exports.h"

using Stellar::Native::Core::Failures::Guard;
using namespace Stellar::Native::JobSystem;
using namespace Stellar::Native::JobSystem::Exports;

StellarResult STELLAR_CALL stellar_jobsystem_create(
    Ptr<const StellarJobSystemDesc> desc, Ptr<Ptr<StellarJobSystem>> system
)
{
    STELLAR_REQUIRE(system)
    if (desc && desc->size < sizeof(StellarJobSystemDesc)) return STELLAR_RESULT_VERSION_MISMATCH;

    *system = nullptr;
    System::JobSystemOptions options{};
    if (desc)
    {
        options.Batch = desc->batch;
        options.History = desc->history;
    }

    return Guard([&]
    {
        *system = reinterpret_cast<StellarJobSystem*>(new System::JobSystem(options));
        return STELLAR_RESULT_OK;
    });
}

StellarResult STELLAR_CALL stellar_jobsystem_destroy(
    Ptr<StellarJobSystem> system
)
{
    STELLAR_REQUIRE(system)

    return Guard([&]
    {
        delete &SystemOf(system);
        return STELLAR_RESULT_OK;
    });
}

StellarResult STELLAR_CALL stellar_jobsystem_get_scheduler(
    Ptr<StellarJobSystem> system, Ptr<Ptr<StellarJobScheduler>> scheduler
)
{
    STELLAR_REQUIRE(system && scheduler)

    *scheduler = reinterpret_cast<StellarJobScheduler*>(&SystemOf(system).GetScheduler());
    return STELLAR_RESULT_OK;
}

StellarResult STELLAR_CALL stellar_jobsystem_get_queue(
    Ptr<StellarJobSystem> system, Ptr<Ptr<StellarJobQueue>> queue
)
{
    STELLAR_REQUIRE(system && queue)

    *queue = reinterpret_cast<StellarJobQueue*>(&SystemOf(system).GetQueue());
    return STELLAR_RESULT_OK;
}

StellarResult STELLAR_CALL stellar_jobsystem_get_pool(
    Ptr<StellarJobSystem> system, Ptr<Ptr<StellarJobThreadPool>> pool
)
{
    STELLAR_REQUIRE(system && pool)

    *pool = reinterpret_cast<StellarJobThreadPool*>(&SystemOf(system).GetPool());
    return STELLAR_RESULT_OK;
}

StellarResult STELLAR_CALL stellar_jobsystem_get_pending_count(
    Ptr<StellarJobSystem> system, Ptr<uint32_t> count
)
{
    STELLAR_REQUIRE(system && count)

    return Guard([&]
    {
        *count = SystemOf(system).GetPendingCount();
        return STELLAR_RESULT_OK;
    });
}
