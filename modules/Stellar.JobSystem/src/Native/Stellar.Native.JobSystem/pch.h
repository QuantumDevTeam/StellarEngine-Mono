// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file pch.h
/// @brief Precompiled header with the standard-library includes used by the module.
#ifndef PCH_H
#define PCH_H

#pragma warning(disable: 4068) // unknown pragma (for clang)
#pragma warning(disable: 4003) // unspecified attribute in macros

// most used lib's
#include <cstddef>
#include <cstdint>
#include <utility>
#include <type_traits>

// threads
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

// additional
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

// kernel
#include "include/Kernel/kernel.h"
#include "include/Kernel/jobs_contracts.h"
// core
#include "include/Core/core.h"
// job system
#include "include/JobSystem/jobsystem.h"

#endif
