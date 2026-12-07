// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file System/JobSystemOptions.h
/// @brief How a job system is made.
#pragma once

namespace Stellar::Native::JobSystem::System
{
    /// @brief How a job system is made. 0 means the default.
    struct JobSystemOptions
    {
        static constexpr uint32_t DefaultBatch = 8;
        static constexpr uint32_t DefaultHistory = 4096;

        /// @brief Pieces a thread takes from the queue at once.
        uint32_t Batch = DefaultBatch;

        /// @brief Ended jobs with a key remembered for those that depend on them later. The oldest is forgotten first:
        /// a job depending on it gets JobCancelReasons::UnknownDependency.
        uint32_t History = DefaultHistory;
    };
}
