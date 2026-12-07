// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

#include "Exports/Exports.h"

using Stellar::Native::Core::Failures::Guard;
using Stellar::Native::Core::Interop::Answer;
using namespace Stellar::Native::JobSystem;
using namespace Stellar::Native::JobSystem::Exports;

StellarResult STELLAR_CALL stellar_jobsystem_queue_enqueue(
    Ptr<StellarJobQueue> queue, Ptr<const StellarJobDesc> desc
)
{
    STELLAR_REQUIRE(queue)

    return Give(desc, [&](Link<Contracts::Job::IJob> job)
    {
        return QueueOf(queue).Enqueue(job);
    });
}

StellarResult STELLAR_CALL stellar_jobsystem_queue_take(
    Ptr<StellarJobQueue> queue, StellarJobExecute execute, Ptr<void*> data, Ptr<StellarUid> key, Ptr<int32_t> taken
)
{
    STELLAR_REQUIRE(queue && execute && data && key && taken)

    return Guard([&]
    {
        // Only a job of this caller: its data means something to it alone
        const Ptr<Contracts::Job::IJob> job = QueueOf(queue).TryDequeue([execute](Link<const Contracts::Job::IJob> candidate)
        {
            const auto* described = dynamic_cast<const Jobs::AbiJob*>(&candidate);
            return described != nullptr && described->GetExecute() == execute;
        });
        if (!job) return Answer(taken, false);

        // Taken jobs are not told they ended: the job is freed here, its data is the caller's
        const auto* described = dynamic_cast<Jobs::AbiJob*>(job.get());
        *data = described->GetData();
        *key = described->GetUid();
        delete described;
        return Answer(taken, true);
    });
}

StellarResult STELLAR_CALL stellar_jobsystem_queue_clear(
    Ptr<StellarJobQueue> queue
)
{
    STELLAR_REQUIRE(queue)

    return Guard([&]
    {
        QueueOf(queue).Clear();
        return STELLAR_RESULT_OK;
    });
}

StellarResult STELLAR_CALL stellar_jobsystem_queue_get_job_count(
    Ptr<StellarJobQueue> queue, Ptr<uint32_t> count
)
{
    STELLAR_REQUIRE(queue && count)

    *count = QueueOf(queue).GetJobCount();
    return STELLAR_RESULT_OK;
}
