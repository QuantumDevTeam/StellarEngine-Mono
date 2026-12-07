// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

#include "Exports/Exports.h"

using Stellar::Native::Core::Failures::Guard;
using Stellar::Native::Core::Interop::Answer;
using namespace Stellar::Native::JobSystem;
using namespace Stellar::Native::JobSystem::Exports;

StellarResult STELLAR_CALL stellar_jobsystem_scheduler_schedule(
    Ptr<StellarJobScheduler> scheduler, Ptr<const StellarJobDesc> desc
)
{
    STELLAR_REQUIRE(scheduler)

    return Give(desc, [&](Link<Contracts::Job::IJob> job)
    {
        return SchedulerOf(scheduler).Schedule(job);
    });
}

StellarResult STELLAR_CALL stellar_jobsystem_scheduler_get_state(
    Ptr<StellarJobScheduler> scheduler, Ptr<const StellarUid> key, Ptr<StellarJobResult> state
)
{
    STELLAR_REQUIRE(scheduler && key && state)

    return Guard([&]
    {
        *state = ToAbi(SchedulerOf(scheduler).GetState(*key));
        return STELLAR_RESULT_OK;
    });
}

StellarResult STELLAR_CALL stellar_jobsystem_scheduler_is_running(
    Ptr<StellarJobScheduler> scheduler, Ptr<int32_t> running
)
{
    STELLAR_REQUIRE(scheduler && running)

    return Answer(running, SchedulerOf(scheduler).IsRunning());
}

StellarResult STELLAR_CALL stellar_jobsystem_scheduler_run(
    Ptr<StellarJobScheduler> scheduler
)
{
    STELLAR_REQUIRE(scheduler)

    return Guard([&]
    {
        SchedulerOf(scheduler).Run();
        return STELLAR_RESULT_OK;
    });
}

StellarResult STELLAR_CALL stellar_jobsystem_scheduler_stop(
    Ptr<StellarJobScheduler> scheduler
)
{
    STELLAR_REQUIRE(scheduler)

    return Guard([&]
    {
        SchedulerOf(scheduler).Stop();
        return STELLAR_RESULT_OK;
    });
}

StellarResult STELLAR_CALL stellar_jobsystem_scheduler_wait_for_completion(
    Ptr<StellarJobScheduler> scheduler, double seconds, Ptr<int32_t> done
)
{
    STELLAR_REQUIRE(scheduler && done)

    return Guard([&]
    {
        return Answer(done, SchedulerOf(scheduler).WaitForCompletion(seconds));
    });
}

StellarResult STELLAR_CALL stellar_jobsystem_scheduler_wait_for(
    Ptr<StellarJobScheduler> scheduler, Ptr<const StellarUid> key, double seconds, Ptr<int32_t> done
)
{
    STELLAR_REQUIRE(scheduler && key && done)

    return Guard([&]
    {
        return Answer(done, SchedulerOf(scheduler).WaitFor(*key, seconds));
    });
}

StellarResult STELLAR_CALL stellar_jobsystem_scheduler_reset(
    Ptr<StellarJobScheduler> scheduler
)
{
    STELLAR_REQUIRE(scheduler)

    return Guard([&]
    {
        SchedulerOf(scheduler).Reset();
        return STELLAR_RESULT_OK;
    });
}
