// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file include/PInvoke/Pool.h
/// @brief The flat calls of the worker threads of a system (IThreadPool of the native kernel).
#pragma once

#include "include/PInvoke/System.h"

/// @brief Starts @p threads threads; a running pool is stopped first. 0 is refused.
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_pool_start(
    Ptr<StellarJobThreadPool> pool, uint32_t threads);

/// @brief Stops the threads after their current batch. @p wait: block until they have exited.
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_pool_stop(
    Ptr<StellarJobThreadPool> pool, int32_t wait);

STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_pool_resize(
    Ptr<StellarJobThreadPool> pool, uint32_t threads, int32_t wait);
STELLAR_JOBSYSTEM_PINVOKE_API StellarResult STELLAR_CALL stellar_jobsystem_pool_get_thread_count(
    Ptr<StellarJobThreadPool> pool, Ptr<uint32_t> count);
