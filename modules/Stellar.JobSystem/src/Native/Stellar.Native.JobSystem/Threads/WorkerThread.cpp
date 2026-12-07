// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "pch.h"
#include "Threads/WorkerThread.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#endif

#include "Planning/Planner.h"

namespace Stellar::Native::JobSystem::Threads
{
    namespace
    {
        void NameThread(uint32_t index)
        {
#ifdef _WIN32
            const std::wstring name = L"Stellar Jobs #" + std::to_wstring(index);
            (void)SetThreadDescription(GetCurrentThread(), name.c_str());
#else
            (void)index;
#endif
        }

        uint64_t CurrentNativeId() noexcept
        {
#ifdef _WIN32
            return GetCurrentThreadId();
#else
            return std::hash<std::thread::id>{}(std::this_thread::get_id());
#endif
        }
    }

    WorkerThread::WorkerThread(Link<Planning::Planner> planner, uint32_t index) :
        _index(index),
        _planner(planner),
        _state(std::make_shared<State>()) {}

    WorkerThread::~WorkerThread()
    {
        RequestStop();
        _planner->WakeAll();
        Join();
    }

    uint64_t WorkerThread::GetNativeId() const noexcept
    {
        return _state->NativeId.load(std::memory_order_acquire);
    }

    bool WorkerThread::IsAlive() const noexcept
    {
        return _state->Alive.load(std::memory_order_acquire);
    }

    void WorkerThread::Start()
    {
        if (_thread.joinable()) return;

        _state->Stop.store(false, std::memory_order_release);
        _thread = std::thread([planner = _planner, state = _state, index = _index]
        {
            NameThread(index);
            state->NativeId.store(CurrentNativeId(), std::memory_order_release);
            state->Alive.store(true, std::memory_order_release);

            planner->Work([&state] { return state->Stop.load(std::memory_order_acquire); });

            state->Alive.store(false, std::memory_order_release);
        });
    }

    void WorkerThread::Join()
    {
        if (!_thread.joinable()) return;

        if (_thread.get_id() == std::this_thread::get_id()) _thread.detach();
        else _thread.join();
    }

    void WorkerThread::RequestStop() const noexcept
    {
        _state->Stop.store(true, std::memory_order_release);
    }
}
