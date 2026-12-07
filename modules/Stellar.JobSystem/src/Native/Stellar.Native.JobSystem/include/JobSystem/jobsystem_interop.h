// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file include/JobSystem/jobsystem_interop.h
/// @brief Umbrella for the wrappers: the classes managed code reaches.
///
/// Everything here is C++20 and pulls in no threading header, so a C++/CLI translation unit (/clr) may include it:
/// the scheduler and the threads are reached through their contracts (Kernel/jobs_contracts.h).
/// Include it after Kernel/kernel.h and JobSystem/jobsystem.h.
///
/// A header of the project is included by its name from the project folder, and Windows does not tell case apart:
/// no header there may be named like an umbrella of this folder (JobSystem.h would be jobsystem.h), or this file
/// would include the umbrella instead. The classes are in folders, so System/JobSystem.h is safe.
#pragma once
// ReSharper disable CppUnusedIncludeDirective

#include "include/Kernel/jobs_contracts.h"

#include "Jobs/AbiJob.h"
#include "Queue/JobQueue.h"
#include "System/JobSystemOptions.h"
#include "System/JobSystem.h"
