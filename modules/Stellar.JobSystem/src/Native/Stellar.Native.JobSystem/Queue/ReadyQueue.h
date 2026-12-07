// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file Queue/ReadyQueue.h
/// @brief The jobs whose dependencies have completed, by priority, and how threads take them in batches.
#pragma once

namespace Stellar::Native::JobSystem::Queue
{
    /// @brief Ready jobs: highest priority first, then in the order they became ready. Not thread-safe: the Planner
    /// locks.
    ///
    /// A job of N parts is cut into pieces of its grain; a thread takes up to a batch of pieces at once, so it locks the
    /// queue once per batch, not once per piece. A job leaves the queue once its last piece is taken.
    class ReadyQueue final
    {
        std::map<int32_t, std::deque<Planning::JobRecord*>, std::greater<>> _buckets;
        uint32_t _count = 0;

    public:
        /// @brief Puts a job at the end of its priority.
        void Push(Link<Planning::JobRecord> record);

        /// @brief Takes a job out, if it is here.
        void Remove(Link<Planning::JobRecord> record);

        /// @brief Takes up to @p batch pieces into @p pieces (cleared first). A big job gives each of @p threads its
        /// share, so one thread never takes it all.
        /// @return Whether a piece was taken.
        bool TakeBatch(Link<std::vector<Piece>> pieces, uint32_t batch, uint32_t threads);

        /// @brief Returns the first job, by priority, that @p which accepts; null when there is none.
        [[nodiscard]] Ptr<Planning::JobRecord> FindFirst(
            const std::function<bool(Link<const Planning::JobRecord>)>& which) const;

        /// @brief Returns the number of jobs some of whose pieces no thread has taken.
        [[nodiscard]] uint32_t GetCount() const noexcept;

        [[nodiscard]] bool IsEmpty() const noexcept;
    };
}
