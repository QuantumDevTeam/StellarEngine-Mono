// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file include/PInvoke/Queue.h
/// @brief The flat calls of the ready queue of a system (IJobQueue of the native kernel).
#pragma once

#include "include/PInvoke/System.h"

/// @brief Puts a job described by @p desc straight into the queue: its dependencies are not looked at.
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_queue_enqueue(
    Ptr<StellarJobQueue> queue, Ptr<const StellarJobDesc> desc);

/// @brief Takes the first ready job with this execute function that no thread has started: it becomes cancelled
/// (STELLAR_JOB_CANCEL_REASON_TAKEN), its finished callback is not called, and the caller owns its data. Its dependents
/// are cancelled.
/// @param taken Whether there was one; @p data and @p key are written only then.
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_queue_take(
    Ptr<StellarJobQueue> queue, StellarJobExecute execute, Ptr<void*> data, Ptr<StellarUid> key, Ptr<int32_t> taken);

/// @brief Cancels every ready job no thread has started (STELLAR_JOB_CANCEL_REASON_CLEARED), and their dependents.
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_queue_clear(
    Ptr<StellarJobQueue> queue);

STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_queue_get_job_count(
    Ptr<StellarJobQueue> queue, Ptr<uint32_t> count);
