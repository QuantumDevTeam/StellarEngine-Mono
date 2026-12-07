// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

#include "Exports/Exports.h"

using Stellar::Native::Core::Failures::Guard;
using namespace Stellar::Native::JobSystem::Exports;

StellarResult STELLAR_CALL stellar_jobsystem_pool_start(
    Ptr<StellarJobThreadPool> pool, uint32_t threads
)
{
    STELLAR_REQUIRE(pool)

    return Guard([&]
    {
        return PoolOf(pool).Start(threads);
    });
}

StellarResult STELLAR_CALL stellar_jobsystem_pool_stop(
    Ptr<StellarJobThreadPool> pool, int32_t wait
)
{
    STELLAR_REQUIRE(pool)

    return Guard([&]
    {
        PoolOf(pool).Stop(wait != 0);
        return STELLAR_RESULT_OK;
    });
}

StellarResult STELLAR_CALL stellar_jobsystem_pool_resize(
    Ptr<StellarJobThreadPool> pool, uint32_t threads, int32_t wait
)
{
    STELLAR_REQUIRE(pool)

    return Guard([&]
    {
        return PoolOf(pool).Resize(threads, wait != 0);
    });
}

StellarResult STELLAR_CALL stellar_jobsystem_pool_get_thread_count(
    Ptr<StellarJobThreadPool> pool, Ptr<uint32_t> count
)
{
    STELLAR_REQUIRE(pool && count)

    *count = PoolOf(pool).GetThreadCount();
    return STELLAR_RESULT_OK;
}
