// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file include/PInvoke/Scheduler.h
/// @brief The flat calls of the planner of a system (IJobScheduler of the native kernel).
#pragma once

#include "include/PInvoke/System.h"

/// @brief Gives a job described by @p desc: it runs once its dependencies have completed. Its finished callback is
/// called once, whatever the status (it may be called before this returns: a dependency that failed).
/// @return STELLAR_RESULT_ALREADY_EXISTS if a job with the same key has not ended.
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_scheduler_schedule(
    Ptr<StellarJobScheduler> scheduler, Ptr<const StellarJobDesc> desc);

/// @brief The state of a job, live or remembered; STELLAR_JOB_STATUS_UNKNOWN for a key it does not know.
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_scheduler_get_state(
    Ptr<StellarJobScheduler> scheduler, Ptr<const StellarUid> key, Ptr<StellarJobResult> state);

STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_scheduler_is_running(
    Ptr<StellarJobScheduler> scheduler, Ptr<int32_t> running);

/// @brief The calling thread works for the scheduler until stellar_jobsystem_scheduler_stop.
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_scheduler_run(
    Ptr<StellarJobScheduler> scheduler);
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_scheduler_stop(
    Ptr<StellarJobScheduler> scheduler);

/// @brief Waits, working meanwhile; @p done tells whether everything (or the job) has ended in time.
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_scheduler_wait_for_completion(
    Ptr<StellarJobScheduler> scheduler, double seconds, Ptr<int32_t> done);
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_scheduler_wait_for(
    Ptr<StellarJobScheduler> scheduler, Ptr<const StellarUid> key, double seconds, Ptr<int32_t> done);

/// @brief Stops the threads, cancels every job not started (STELLAR_JOB_CANCEL_REASON_RESET), forgets the ended ones.
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_scheduler_reset(
    Ptr<StellarJobScheduler> scheduler);
