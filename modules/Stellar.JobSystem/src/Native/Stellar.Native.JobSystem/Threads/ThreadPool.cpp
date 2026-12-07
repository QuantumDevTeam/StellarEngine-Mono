// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "pch.h"
#include "Threads/ThreadPool.h"

#include "Planning/Planner.h"

namespace Stellar::Native::JobSystem::Threads
{
    ThreadPool::ThreadPool(Link<Planning::Planner> planner, Link<Contracts::Queue::IJobQueue> queue) noexcept :
        _planner(planner),
        _queue(queue) {}

    ThreadPool::~ThreadPool()
    {
        Stop(true);
    }

    Ptr<Contracts::Queue::IJobQueue> ThreadPool::GetJobQueue() noexcept
    {
        return _queue;
    }

    uint32_t ThreadPool::GetThreadCount() const noexcept
    {
        return _count.load(std::memory_order_acquire);
    }

    StellarResult ThreadPool::Start(uint32_t threads)
    {
        if (threads == 0) return STELLAR_RESULT_INVALID_ARGUMENT;

        Stop(true);

        std::scoped_lock lock(_mutex);
        for (uint32_t index = 0; index < threads; ++index)
        {
            auto& thread = _threads.emplace_back(std::make_unique<WorkerThread>(*_planner, index));
            thread->Start();
        }
        _count.store(threads, std::memory_order_release);
        return STELLAR_RESULT_OK;
    }

    void ThreadPool::Stop(bool wait)
    {
        std::vector<std::unique_ptr<WorkerThread>> stopping;
        {
            std::scoped_lock lock(_mutex);
            stopping = std::move(_threads);
            _threads.clear();
            _count.store(0, std::memory_order_release);

            for (const auto& thread : stopping)
                thread->RequestStop();

            if (!wait)
            {
                _planner->RequestCancel();
                for (auto& thread : stopping)
                    _retired.push_back(std::move(thread));
                stopping.clear();
            }
            else
            {
                for (auto& thread : _retired)
                    stopping.push_back(std::move(thread));
                _retired.clear();
            }
        }
        _planner->WakeAll();

        // Joined outside the lock: a thread that is joined may still be finishing a batch that calls Start or Stop
        for (const auto& thread : stopping)
            thread->Join();
    }

    StellarResult ThreadPool::Resize(uint32_t threads, bool wait)
    {
        if (threads == 0) return STELLAR_RESULT_INVALID_ARGUMENT;
        if (threads == GetThreadCount()) return STELLAR_RESULT_OK;

        if (!wait) _planner->RequestCancel();
        return Start(threads);
    }
}
