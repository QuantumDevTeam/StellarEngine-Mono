// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "pch.h"
#include "Queue/Piece.h"

#include <exception>

#include "Planning/JobRecord.h"

namespace Stellar::Native::JobSystem::Queue
{
    void Piece::Run(Link<Contracts::Job::IJobContext> context) noexcept
    {
        if (Record->Failed.load(std::memory_order_acquire)) return;

        try
        {
            Code = Record->Job->Execute(context, Begin, End);
        }
        catch (const std::exception& exception)
        {
            Code = STELLAR_RESULT_NATIVE_EXCEPTION;
            try
            {
                Message = exception.what();
            }
            catch (...)  // NOLINT(bugprone-empty-catch)
            {
                // No memory for the message: the code tells enough
            }
        }
        catch (...)
        {
            Code = STELLAR_RESULT_NATIVE_EXCEPTION;
        }

        if (Code != STELLAR_RESULT_OK) Record->Failed.store(true, std::memory_order_release);
    }

    uint32_t Piece::GetSize() const noexcept
    {
        return End - Begin;
    }
}
