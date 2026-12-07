// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file include/PInvoke/exports.h
/// @brief The flat exports of Stellar.Native.JobSystem, for P/Invoke: one header per class.
///
/// This library only translates: every function calls a class of Stellar.Native.JobSystem. Its one client is
/// Stellar.Native.JobSystem.Wrapper.Managed, which turns these functions back into classes.
///
/// Conventions: those of every flat export (Interop/Exports.h of the native core), and pointer parameters are Ptr:
/// pointer-sized and trivially copyable, so for the x64 calling convention they are plain pointers.
#pragma once
// ReSharper disable CppUnusedIncludeDirective

#include "include/PInvoke/macro.h"

#include "include/PInvoke/Library.h"
#include "include/PInvoke/System.h"
#include "include/PInvoke/Scheduler.h"
#include "include/PInvoke/Queue.h"
#include "include/PInvoke/Pool.h"
