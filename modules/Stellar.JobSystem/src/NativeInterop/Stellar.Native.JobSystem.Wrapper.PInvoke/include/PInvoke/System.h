// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file include/PInvoke/System.h
/// @brief The flat calls of Stellar::Native::JobSystem::System::JobSystem: making one, and reaching its parts.
#pragma once

#include "include/PInvoke/macro.h"

/// @brief The planner of a system (an IJobScheduler). Opaque; lives as long as its system.
using StellarJobScheduler = struct StellarJobScheduler;

/// @brief The ready queue of a system (a JobQueue). Opaque; lives as long as its system.
using StellarJobQueue = struct StellarJobQueue;

/// @brief The worker threads of a system (an IThreadPool). Opaque; lives as long as its system.
using StellarJobThreadPool = struct StellarJobThreadPool;

/// @brief Creates a system, its threads not started; the caller destroys it.
/// @param desc How; null for the defaults.
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_create(
    Ptr<const StellarJobSystemDesc> desc, Ptr<Ptr<StellarJobSystem>> system);

/// @brief Stops the threads, cancels every job left and destroys the system. Null is refused.
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_destroy(
    Ptr<StellarJobSystem> system);

STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_get_scheduler(
    Ptr<StellarJobSystem> system, Ptr<Ptr<StellarJobScheduler>> scheduler);
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_get_queue(
    Ptr<StellarJobSystem> system, Ptr<Ptr<StellarJobQueue>> queue);
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_get_pool(
    Ptr<StellarJobSystem> system, Ptr<Ptr<StellarJobThreadPool>> pool);
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_get_pending_count(
    Ptr<StellarJobSystem> system, Ptr<uint32_t> count);
