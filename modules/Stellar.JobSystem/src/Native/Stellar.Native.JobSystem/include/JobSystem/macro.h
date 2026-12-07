// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file include/JobSystem/macro.h
/// @brief Export macros of Stellar.Native.JobSystem.
#pragma once

/// @brief Marks a symbol as part of the C++ surface of Stellar.Native.JobSystem.
#ifdef STELLAR_JOBSYSTEM_EXPORTS
#define STELLAR_JOBSYSTEM_API STELLAR_DLL_EXPORT
#else
#define STELLAR_JOBSYSTEM_API STELLAR_DLL_IMPORT
#endif
