// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file Jobs/JobKey.h
/// @brief The key of a job (a StellarUid) in hashed containers.
#pragma once

namespace Stellar::Native::JobSystem::Jobs
{
    /// @brief Hash of a key: its 16 bytes are random already.
    struct KeyHash
    {
        [[nodiscard]] size_t operator()(Link<const StellarUid> key) const noexcept;
    };

    /// @brief Equality of keys, byte by byte.
    struct KeyEqual
    {
        [[nodiscard]] bool operator()(Link<const StellarUid> left, Link<const StellarUid> right) const noexcept;
    };

    /// @brief Returns whether a key is the null one (all zeroes): a job nobody can wait for.
    [[nodiscard]] bool IsNullKey(Link<const StellarUid> key) noexcept;
}
