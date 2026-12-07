// Stellar.JobSystem
// Copyright (c) 2026 QuantumDevTeam
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "pch.h"
#include "Planning/Planner.h"

#include "Jobs/JobContext.h"
#include "System/JobSystemOptions.h"

namespace Stellar::Native::JobSystem::Planning
{
    using Contracts::JobCancelReasons;
    using Contracts::JobStatus;

    Planner::Planner(
        Link<const System::JobSystemOptions> options
    ) : _batch(options.Batch == 0
                   ? System::JobSystemOptions::DefaultBatch
                   : options.Batch),
        _history(options.History == 0
                     ? System::JobSystemOptions::DefaultHistory
                     : options.History),
        _graph(_history, _ready) {}

    Planner::~Planner()
    {
        JobEnds ended;
        {
            std::scoped_lock lock(_mutex);
            // No thread runs a piece now: whatever is left, started or not, will never end by itself
            _graph.CancelWhere([](Link<const JobRecord>) { return true; }, JobCancelReasons::Reset, ended);
            Ended(ended);
        }
        Notify(ended);
    }

    void Planner::SetScheduler(Ptr<Contracts::Scheduler::IJobScheduler> scheduler) noexcept
    {
        _scheduler = scheduler;
    }

    // ---- Outside the lock -------------------------------------------------------------------------------------------

    void Planner::Ended(Link<JobEnds> ended)
    {
        // Under the lock, after every change: new ready jobs wake the workers, ended ones the waiters
        _notifying += static_cast<uint32_t>(ended.size());
        if (!_ready.IsEmpty()) _workAvailable.notify_all();
        _jobEnded.notify_all();
    }

    void Planner::Notify(Link<JobEnds> ended)
    {
        if (ended.empty()) return;

        for (JobEnd& end : ended)
            end.Job->OnEnded(end.State, {
                                 .data = end.Message.data(),
                                 .size = end.Message.size()
                             });

        std::scoped_lock lock(_mutex);
        _notifying -= static_cast<uint32_t>(ended.size());
        ended.clear();
        _jobEnded.notify_all();
    }

    void Planner::RunBatch(Link<std::vector<Queue::Piece>> pieces)
    {
        for (Queue::Piece& piece : pieces)
        {
            Jobs::JobContext context(*piece.Record->Job, _scheduler, _cancellations);
            piece.Run(context);
        }

        JobEnds ended;
        {
            std::scoped_lock lock(_mutex);
            for (Queue::Piece& piece : pieces)
                _graph.PieceDone(piece, ended);
            Ended(ended);
        }
        pieces.clear();
        Notify(ended);
    }

    // ---- Inside the lock --------------------------------------------------------------------------------------------

    bool Planner::WaitUntil(const std::function<bool()>& done, double seconds)
    {
        const bool forever = seconds < 0 || std::isinf(seconds);
        const auto deadline = std::chrono::steady_clock::now() +
                              std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                                  std::chrono::duration<double>(forever ? 0.0 : seconds));

        std::vector<Queue::Piece> pieces;
        std::unique_lock lock(_mutex);
        while (!done())
        {
            // The waiting thread works too: waiting from inside a job never blocks a worker for nothing
            if (_ready.TakeBatch(pieces, _batch, std::max<uint32_t>(1, _working)))
            {
                lock.unlock();
                RunBatch(pieces);
                lock.lock();
                continue;
            }

            if (forever) _jobEnded.wait(lock);
            else if (_jobEnded.wait_until(lock, deadline) == std::cv_status::timeout) return done();
        }
        return true;
    }

    // ---- Jobs --------------------------------------------------------------------------------------------------------

    StellarResult Planner::Submit(Link<Contracts::Job::IJob> job, bool planned)
    {
        JobEnds ended;
        StellarResult result;
        {
            std::scoped_lock lock(_mutex);
            result = _graph.Add(job, planned, ended);
            Ended(ended);
        }
        Notify(ended);
        return result;
    }

    Contracts::JobState Planner::GetState(Link<const StellarUid> key) const
    {
        std::scoped_lock lock(_mutex);
        if (const Ptr<const JobRecord> record = _graph.Find(key)) return record->GetState();
        if (const Ptr<const Contracts::JobState> state = _history.Find(key)) return *state;
        return {.Job = key};
    }

    Ptr<Contracts::Job::IJob> Planner::Take(const std::function<bool(Link<const Contracts::Job::IJob>)>& which)
    {
        JobEnds ended;
        Ptr<Contracts::Job::IJob> job;
        {
            std::scoped_lock lock(_mutex);
            job = _graph.Take(which, ended);
            Ended(ended);
        }
        Notify(ended);
        return job;
    }

    void Planner::Clear()
    {
        JobEnds ended;
        {
            std::scoped_lock lock(_mutex);
            _graph.CancelWhere([](Link<const JobRecord> record)
            {
                return record.Status == JobStatus::Ready;
            }, JobCancelReasons::Cleared, ended);
            Ended(ended);
        }
        Notify(ended);
    }

    void Planner::Reset()
    {
        JobEnds ended;
        {
            std::scoped_lock lock(_mutex);
            _graph.CancelWhere([](Link<const JobRecord> record)
            {
                return record.Status == JobStatus::Waiting || record.Status == JobStatus::Ready;
            }, JobCancelReasons::Reset, ended);
            _history.Clear();
            Ended(ended);
        }
        Notify(ended);
    }

    uint32_t Planner::GetPendingCount() const
    {
        std::scoped_lock lock(_mutex);
        return _graph.GetPendingCount();
    }

    uint32_t Planner::GetReadyCount() const
    {
        std::scoped_lock lock(_mutex);
        return _ready.GetCount();
    }

    // ---- Threads -----------------------------------------------------------------------------------------------------

    void Planner::Work(const std::function<bool()>& stopRequested)
    {
        std::vector<Queue::Piece> pieces;
        pieces.reserve(_batch);

        std::unique_lock lock(_mutex);
        ++_working;
        while (true)
        {
            _workAvailable.wait(lock, [&]
            {
                return stopRequested() || !_ready.IsEmpty();
            });
            if (stopRequested()) break;

            _ready.TakeBatch(pieces, _batch, _working);
            lock.unlock();
            RunBatch(pieces);
            lock.lock();
        }
        --_working;
    }

    void Planner::WakeAll()
    {
        // Under the lock: a thread between reading its stop request and sleeping would miss the wake-up
        std::scoped_lock lock(_mutex);
        _workAvailable.notify_all();
    }

    bool Planner::WaitForAll(double seconds)
    {
        return WaitUntil([this]
        {
            return _graph.GetPendingCount() == 0 && _notifying == 0;
        }, seconds);
    }

    bool Planner::WaitFor(Link<const StellarUid> key, double seconds)
    {
        return WaitUntil([this, &key]
        {
            return !_graph.Find(key) && _notifying == 0;
        }, seconds);
    }

    void Planner::RequestCancel() noexcept
    {
        _cancellations.fetch_add(1, std::memory_order_acq_rel);
    }
}
