// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "pch.h"
#include "Planning/JobHistory.h"

namespace Stellar::Native::JobSystem::Planning
{
    JobHistory::JobHistory(
        uint32_t limit
    ) noexcept : _limit(limit) {}

    void JobHistory::Remember(Link<const Contracts::JobState> state)
    {
        if (Jobs::IsNullKey(state.Job)) return;

        auto [it, added] = _states.insert_or_assign(state.Job, state);
        if (!added) return;

        _order.push_back(state.Job);
        while (_order.size() > _limit)
        {
            _states.erase(_order.front());
            _order.pop_front();
        }
    }

    Ptr<const Contracts::JobState> JobHistory::Find(Link<const StellarUid> key) const noexcept
    {
        const auto found = _states.find(key);
        return found == _states.end() ? nullptr : &found->second;
    }

    void JobHistory::Clear() noexcept
    {
        _states.clear();
        _order.clear();
    }
}
