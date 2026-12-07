// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

/// @file Jobs/AbiJob.h
/// @brief A job described by the C ABI: a function, its data, and the keys it waits for.
#pragma once

namespace Stellar::Native::JobSystem::Jobs
{
    /// @brief A job described by StellarJobDesc (JobSystem/Abi/JobDesc.h of the kernel).
    ///
    /// Made by the flat exports for a job given from another language, and freed by itself when it ends (OnEnded):
    /// nobody else holds it. A job taken out of the queue is not told it ended: whoever took it frees it.
    class STELLAR_JOBSYSTEM_API AbiJob final
            : public Contracts::Job::IJob
    {
        StellarJobDesc _desc;
        std::vector<StellarUid> _dependencies;

    public:
        /// @brief Copies the description, the keys it points to included.
        explicit AbiJob(Link<const StellarJobDesc> desc);

        AbiJob(const AbiJob&) = delete;
        AbiJob& operator=(const AbiJob&) = delete;

        // ---- IJob ----

        [[nodiscard]] StellarUid GetUid() const noexcept override;
        [[nodiscard]] int32_t GetPriority() const noexcept override;
        [[nodiscard]] std::span<const StellarUid> GetDependencies() const noexcept override;
        [[nodiscard]] uint32_t GetCount() const noexcept override;
        [[nodiscard]] uint32_t GetGrain() const noexcept override;

        StellarResult Execute(Link<Contracts::Job::IJobContext> context, uint32_t begin, uint32_t end) override;

        /// @brief Calls the finished callback of the description, then frees the job.
        void OnEnded(Link<const Contracts::JobState> state, StellarStringView message) noexcept override;

        // ---- The description ----

        /// @brief Returns the function that runs the parts: tells the jobs of one caller apart.
        [[nodiscard]] StellarJobExecute GetExecute() const noexcept;

        /// @brief Returns the data given to the function and to the callback.
        [[nodiscard]] void* GetData() const noexcept;
    };
}
