// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file Planning/JobHistory.h
/// @brief The ended jobs with a key, remembered for the jobs that depend on them later.
#pragma once

#include "Jobs/JobKey.h"

namespace Stellar::Native::JobSystem::Planning
{
    /// @brief The states of ended jobs, by key. The oldest is forgotten first once there are more than the limit: a
    /// job depending on it then gets JobCancelReasons::UnknownDependency. Not thread-safe: the Planner locks.
    class JobHistory final
    {
        uint32_t _limit;
        std::unordered_map<StellarUid, Contracts::JobState, Jobs::KeyHash, Jobs::KeyEqual> _states;
        std::deque<StellarUid> _order;

    public:
        explicit JobHistory(uint32_t limit) noexcept;

        /// @brief Remembers the state of a job that ended; a job without a key is not remembered.
        void Remember(Link<const Contracts::JobState> state);

        /// @brief Returns the state a job ended with; null when it is not remembered.
        [[nodiscard]] Ptr<const Contracts::JobState> Find(Link<const StellarUid> key) const noexcept;

        /// @brief Forgets every job.
        void Clear() noexcept;
    };
}
