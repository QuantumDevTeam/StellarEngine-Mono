// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "pch.h"
#include "Planning/JobGraph.h"

#include <ranges>

#include "Planning/JobHistory.h"
#include "Queue/Piece.h"
#include "Queue/ReadyQueue.h"

namespace Stellar::Native::JobSystem::Planning
{
    using Contracts::JobCancelReasons;
    using Contracts::JobStatus;

    JobGraph::JobGraph(
        Link<JobHistory> history,
        Link<Queue::ReadyQueue> ready
    ) noexcept : _history(history),
                 _ready(ready) {}

    JobGraph::Verdict JobGraph::Judge(std::span<const StellarUid> dependencies) const
    {
        Verdict verdict;
        for (const StellarUid& key : dependencies)
        {
            if (const auto found = _byKey.find(key); found != _byKey.end())
            {
                verdict.Live.push_back(found->second);
                continue;
            }

            auto reason = JobCancelReasons::UnknownDependency;
            StellarUid root = key;
            if (const Ptr<const Contracts::JobState> state = _history.Find(key))
            {
                if (state->Status == JobStatus::Completed) continue;
                if (state->Status == JobStatus::Failed)
                {
                    reason = JobCancelReasons::DependencyFailed;
                }
                else
                {
                    reason = JobCancelReasons::DependencyCancelled | state->CancelReasons;
                    if (!Jobs::IsNullKey(state->Cause))
                        root = state->Cause;
                }
            }

            verdict.Reasons |= reason;
            if (Jobs::IsNullKey(verdict.Cause))
                verdict.Cause = root;
        }
        return verdict;
    }

    void JobGraph::Cancel(
        Link<JobRecord> record,
        JobCancelReasons reasons,
        Link<const StellarUid> cause,
        Link<JobEnds> ended
    )
    {
        if (record.HasEnded()) return;

        _ready.Remove(record);
        record.Status = JobStatus::Cancelled;
        record.CancelReasons |= reasons;
        record.Cause = cause;
        End(record, ended);
    }

    void JobGraph::ReleaseIfDone(Link<JobRecord> record)
    {
        if (record.WaitingFor == 0 && record.HasEnded()) _records.erase(&record);
    }

    void JobGraph::End(Link<JobRecord> record, Link<JobEnds> ended)
    {
        --_pending;
        const Contracts::JobState state = record.GetState();
        _history.Remember(state);
        if (record.HasKey())
            _byKey.erase(record.Key);

        // Waiters wait for the news too: whoever waits for a job may read what the job did when told
        if (record.TellEnd)
            ended.push_back({
                .Job = record.Job,
                .State = state,
                .Message = std::move(record.Message)
            });

        // What the dependents learn from this job
        auto reasons = JobCancelReasons::None;
        StellarUid cause = record.Key;
        if (record.Status == JobStatus::Failed)
        {
            reasons = JobCancelReasons::DependencyFailed;
        }
        else if (record.Status == JobStatus::Cancelled)
        {
            reasons = JobCancelReasons::DependencyCancelled | record.CancelReasons;
            if (!Jobs::IsNullKey(record.Cause))
                cause = record.Cause;
        }

        const std::vector<JobRecord*> dependents = std::move(record.Dependents);
        for (JobRecord* dependent : dependents)
        {
            --dependent->WaitingFor;
            if (dependent->HasEnded())
            {
                // Cancelled earlier, kept only for this pointer
                ReleaseIfDone(*dependent);
                continue;
            }

            if (reasons != JobCancelReasons::None) Cancel(*dependent, reasons, cause, ended);
            else if (dependent->WaitingFor == 0) MakeReady(*dependent, ended);
        }

        ReleaseIfDone(record);
    }

    void JobGraph::MakeReady(Link<JobRecord> record, Link<JobEnds> ended)
    {
        if (record.Count == 0)
        {
            record.Status = JobStatus::Completed;
            End(record, ended);
            return;
        }

        record.Status = JobStatus::Ready;
        _ready.Push(record);
    }

    StellarResult JobGraph::Add(Link<Contracts::Job::IJob> job, bool planned, Link<JobEnds> ended)
    {
        const StellarUid key = job.GetUid();
        if (!Jobs::IsNullKey(key) && _byKey.contains(key)) return STELLAR_RESULT_ALREADY_EXISTS;

        const Verdict verdict = planned ? Judge(job.GetDependencies()) : Verdict{};

        auto owned = std::make_unique<JobRecord>(job);
        JobRecord& record = *owned;
        _records.emplace(&record, std::move(owned));
        if (record.HasKey()) _byKey.emplace(record.Key, &record);
        ++_pending;

        if (verdict.Reasons != JobCancelReasons::None)
        {
            Cancel(record, verdict.Reasons, verdict.Cause, ended);
            return STELLAR_RESULT_OK;
        }

        for (JobRecord* dependency : verdict.Live)
        {
            dependency->Dependents.push_back(&record);
            ++record.WaitingFor;
        }
        if (record.WaitingFor == 0) MakeReady(record, ended);
        return STELLAR_RESULT_OK;
    }

    void JobGraph::PieceDone(Link<Queue::Piece> piece, Link<JobEnds> ended)
    {
        JobRecord& record = *piece.Record;
        if (piece.Code != STELLAR_RESULT_OK && record.Code == STELLAR_RESULT_OK)
        {
            record.Code = piece.Code;
            record.Message = std::move(piece.Message);
        }

        record.DoneParts += piece.GetSize();
        if (record.DoneParts != record.Count || record.HasEnded()) return;

        record.Status = record.Code == STELLAR_RESULT_OK ? JobStatus::Completed : JobStatus::Failed;
        End(record, ended);
    }

    Ptr<Contracts::Job::IJob> JobGraph::Take(
        const std::function<bool(Link<const Contracts::Job::IJob>)>& which,
        Link<JobEnds> ended
    )
    {
        const Ptr<JobRecord> found = _ready.FindFirst([&](Link<const JobRecord> record)
        {
            return record.NextPart == 0 && which(*record.Job);
        });
        if (!found) return nullptr;

        // The caller owns it now: it is not told that it ended
        const Ptr<Contracts::Job::IJob> job = found->Job;
        found->TellEnd = false;
        Cancel(*found, JobCancelReasons::Taken, StellarUid{}, ended);
        return job;
    }

    void JobGraph::CancelWhere(
        const std::function<bool(Link<const JobRecord>)>& which,
        JobCancelReasons reason,
        Link<JobEnds> ended
    )
    {
        // Chosen first: cancelling one job ends, and deletes, others
        std::vector<JobRecord*> chosen;
        for (const auto& record : _records | std::views::keys)
            if (!record->HasEnded() && which(*record)) chosen.push_back(record);

        // Kept alive while the loop runs: one cancel may delete a job chosen later
        for (JobRecord* record : chosen)
            ++record->WaitingFor;
        for (JobRecord* record : chosen)
            Cancel(*record, reason, StellarUid{}, ended);
        for (JobRecord* record : chosen)
        {
            --record->WaitingFor;
            ReleaseIfDone(*record);
        }
    }

    Ptr<const JobRecord> JobGraph::Find(Link<const StellarUid> key) const noexcept
    {
        const auto found = _byKey.find(key);
        return found == _byKey.end() ? nullptr : found->second;
    }

    uint32_t JobGraph::GetPendingCount() const noexcept
    {
        return _pending;
    }
}
