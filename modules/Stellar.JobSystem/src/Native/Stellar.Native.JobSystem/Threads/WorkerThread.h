// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file Threads/WorkerThread.h
/// @brief One worker thread of a job system.
#pragma once

namespace Stellar::Native::JobSystem::Threads
{
    /// @brief One worker thread: it works for the planner until it is asked to stop, and sleeps while the queue is
    /// empty. Seen by debuggers and profilers as "Stellar Jobs #<index>".
    class WorkerThread final
            : public Contracts::Threads::IThread
    {
        // Shared with the thread: a thread left to exit by itself outlives this object
        struct State
        {
            std::atomic<bool> Stop{false};
            std::atomic<bool> Alive{false};
            std::atomic<uint64_t> NativeId{0};
        };

        uint32_t _index;
        Ptr<Planning::Planner> _planner;
        std::shared_ptr<State> _state;

        std::thread _thread; // System thread obj

    public:
        WorkerThread(Link<Planning::Planner> planner, uint32_t index);

        /// @brief Asks the thread to stop and joins it.
        ~WorkerThread() override;

        WorkerThread(const WorkerThread&) = delete;
        WorkerThread& operator=(const WorkerThread&) = delete;

        [[nodiscard]] uint64_t GetNativeId() const noexcept override;
        [[nodiscard]] bool IsAlive() const noexcept override;

        /// напиши пожалуйста снова, я случайно удалил. Прошу дели геттеры и методы. + дели хотябы визуально методы, которые пришли от наследования и те, что появились в этом классе
        void Start() override;
        void Join() override;

        /// @brief Asks the thread to exit after its current batch. Planner::WakeAll() wakes it if it sleeps.
        void RequestStop() const noexcept;
    };
}
