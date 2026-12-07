// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file Queue/Piece.h
/// @brief A piece of a job handed to a thread.
#pragma once

namespace Stellar::Native::JobSystem::Queue
{
    /// @brief The parts [Begin, End) of a job, handed to a thread.
    struct Piece
    {
        Ptr<Planning::JobRecord> Record;
        uint32_t Begin = 0;
        uint32_t End = 0;

        /// @brief What the run returned, and what a failure told.
        StellarResult Code = STELLAR_RESULT_OK;
        std::string Message;

        /// @brief Runs the parts, outside the lock; skipped when another piece of the job has failed. Never throws: an
        /// exception fails the job with STELLAR_RESULT_NATIVE_EXCEPTION.
        void Run(Link<Contracts::Job::IJobContext> context) noexcept;

        /// @brief Returns the number of parts.
        [[nodiscard]] uint32_t GetSize() const noexcept;
    };
}
