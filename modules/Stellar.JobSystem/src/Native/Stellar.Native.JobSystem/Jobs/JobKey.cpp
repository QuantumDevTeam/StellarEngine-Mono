// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "pch.h"
#include "Jobs/JobKey.h"

#include <cstring>

namespace Stellar::Native::JobSystem::Jobs
{
    size_t KeyHash::operator()(Link<const StellarUid> key) const noexcept
    {
        uint64_t low = 0;
        uint64_t high = 0;
        std::memcpy(&low, key.bytes, 8);
        std::memcpy(&high, key.bytes + 8, 8);
        return low ^ high * 0x9E3779B97F4A7C15ull;
    }

    bool KeyEqual::operator()(Link<const StellarUid> left, Link<const StellarUid> right) const noexcept
    {
        return std::memcmp(left.bytes, right.bytes, sizeof(left.bytes)) == 0;
    }

    bool IsNullKey(Link<const StellarUid> key) noexcept
    {
        constexpr StellarUid null{};
        return KeyEqual{}(key, null);
    }
}
