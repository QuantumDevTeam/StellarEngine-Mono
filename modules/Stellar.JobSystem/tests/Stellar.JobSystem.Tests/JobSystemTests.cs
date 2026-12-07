using System.Collections.Concurrent;

using Stellar.Kernel;
using Stellar.Kernel.FailureSystem;
using Stellar.Kernel.JobSystem;
using Stellar.Kernel.Lifecycle;

namespace Stellar.JobSystem.Tests;

public sealed class JobSystemTests
{
    [Fact]
    public void AJob_RunsOnAThreadOfThePool_AndCompletes()
    {
        using var test = new TestSystem(threads: 2);
        int caller = Environment.CurrentManagedThreadId;
        int ranOn = 0;
        using var ran = new ManualResetEventSlim();
        var job = new Job(_ =>
        {
            ranOn = Environment.CurrentManagedThreadId;
            ran.Set();
        });

        test.Scheduler.Schedule(job);
        // Not WaitFor: a thread that waits for jobs runs them, and this one must be run by the pool
        ran.Wait(TimeSpan.FromSeconds(TestSystem.Timeout)).Should().BeTrue();
        test.Scheduler.WaitFor(job.UID, TestSystem.Timeout).Should().BeTrue();

        test.Scheduler.GetState(job.UID).Status.Should().Be(JobStatus.Completed);
        test.Ended(job).Status.Should().Be(JobStatus.Completed);
        ranOn.Should().NotBe(0).And.NotBe(caller);
    }

    [Fact]
    public void WithoutThreads_TheWaitingThreadRunsTheJobs()
    {
        using var test = new TestSystem();
        int ranOn = 0;
        var job = new Job(_ => ranOn = Environment.CurrentManagedThreadId);

        test.Scheduler.Schedule(job);
        test.System.PendingCount.Should().Be(1);
        test.WaitAll();

        ranOn.Should().Be(Environment.CurrentManagedThreadId);
        test.System.PendingCount.Should().Be(0);
    }

    [Fact]
    public void Dependencies_RunFirst()
    {
        using var test = new TestSystem(threads: 4);
        var order = new ConcurrentQueue<string>();
        var a = new Job(_ => order.Enqueue("a"));
        var b = new Job(_ => order.Enqueue("b")) { Dependencies = [a.UID] };
        var c = new Job(_ => order.Enqueue("c")) { Dependencies = [a.UID] };
        var d = new Job(_ => order.Enqueue("d")) { Dependencies = [b.UID, c.UID] };

        test.Scheduler.Schedule([a, b, c, d]);
        test.WaitAll();

        string[] ran = order.ToArray();
        ran.Should().HaveCount(4);
        ran.First().Should().Be("a");
        ran.Last().Should().Be("d");
    }

    [Fact]
    public void ADependencyThatCompletedBefore_IsRemembered()
    {
        using var test = new TestSystem(threads: 1);
        var first = new Job(_ => { });
        test.Scheduler.Schedule(first);
        test.WaitAll();

        bool ran = false;
        var later = new Job(_ => ran = true) { Dependencies = [first.UID] };
        test.Scheduler.Schedule(later);
        test.WaitAll();

        ran.Should().BeTrue();
    }

    [Fact]
    public void HigherPriority_RunsFirst()
    {
        // No threads: the waiting thread takes the jobs one by one, in the order of the queue
        using var test = new TestSystem();
        var order = new List<int>();
        foreach (int priority in new[] { 1, 5, 3, 5 })
            test.Scheduler.Schedule(new Job(_ => order.Add(priority)) { Priority = priority });

        test.WaitAll();

        order.Should().Equal(5, 5, 3, 1);
    }

    [Fact]
    public void AParallelJob_RunsEveryIndexOnce_OnSeveralThreads()
    {
        using var test = new TestSystem(threads: 4);
        const int count = 100_000;
        int[] hits = new int[count];
        var threads = new ConcurrentDictionary<int, bool>();
        var job = new ParallelForJob(count, (index, _) =>
        {
            Interlocked.Increment(ref hits[index]);
            threads.TryAdd(Environment.CurrentManagedThreadId, true);
            Thread.SpinWait(50);
        }) { Grain = 256 };

        test.Scheduler.Schedule(job);
        test.WaitAll();

        hits.Should().OnlyContain(hit => hit == 1);
        test.Scheduler.GetState(job.UID).Status.Should().Be(JobStatus.Completed);
        if (Environment.ProcessorCount > 1) threads.Count.Should().BeGreaterThan(1);
    }

    [Fact]
    public void AnEmptyParallelJob_CompletesAtOnce()
    {
        using var test = new TestSystem();
        var job = new ParallelForJob(0, (_, _) => throw new InvalidOperationException());

        test.Scheduler.Schedule(job);

        test.Scheduler.GetState(job.UID).Status.Should().Be(JobStatus.Completed);
    }

    [Fact]
    public void AFailedJob_CancelsTheJobsThatDependOnIt_AndTheyTellWhy()
    {
        using var test = new TestSystem(threads: 2);
        var a = new Job(_ => throw new InvalidOperationException("broken"));
        var b = new Job(_ => { }) { Dependencies = [a.UID] };
        var c = new Job(_ => { }) { Dependencies = [b.UID] };
        var free = new Job(_ => { });

        test.Scheduler.Schedule([a, b, c, free]);
        test.WaitAll();

        JobState failed = test.Ended(a);
        failed.Status.Should().Be(JobStatus.Failed);
        failed.Exception.Should().BeOfType<InvalidOperationException>().Which.Message.Should().Be("broken");

        JobState second = test.Ended(b);
        second.Status.Should().Be(JobStatus.Cancelled);
        second.CancelReasons.Should().Be(JobCancelReasons.DependencyFailed);
        second.Cause.Should().Be(a.UID);

        JobState third = test.Ended(c);
        third.Status.Should().Be(JobStatus.Cancelled);
        third.CancelReasons.Should().Be(JobCancelReasons.DependencyCancelled | JobCancelReasons.DependencyFailed);
        third.Cause.Should().Be(a.UID, "the end of a chain still names the job that failed");
        third.Describe().Should().Contain(a.UID.ToString());

        test.Ended(free).Status.Should().Be(JobStatus.Completed, "a failure does not stop the system");
        test.Scheduler.GetState(c.UID).Should().Be(new JobState(c.UID, JobStatus.Cancelled,
            JobCancelReasons.DependencyCancelled | JobCancelReasons.DependencyFailed, a.UID));
    }

    [Fact]
    public void Failures_AreReported_CancellationsAsWarnings()
    {
        using var test = new TestSystem(threads: 1);
        var a = new Job(_ => throw new InvalidOperationException("broken"));
        var b = new Job(_ => { }) { Dependencies = [a.UID] };

        test.Scheduler.Schedule([a, b]);
        test.WaitAll();

        IReadOnlyList<Failure> failures = test.System.Catcher.Failures;
        failures.Should().HaveCount(2);
        failures.Should().ContainSingle(failure => failure.Exception is InvalidOperationException);
        failures.Should().ContainSingle(failure => failure.Level == FailureLevel.Warning);
    }

    [Fact]
    public void ADependencyThatFailedBefore_CancelsAtOnce()
    {
        using var test = new TestSystem();
        var a = new Job(_ => throw new InvalidOperationException());
        test.Scheduler.Schedule(a);
        test.WaitAll();

        var b = new Job(_ => { }) { Dependencies = [a.UID] };
        test.Scheduler.Schedule(b);

        test.Ended(b).Should().Be(new JobState(b.UID, JobStatus.Cancelled, JobCancelReasons.DependencyFailed, a.UID));
    }

    [Fact]
    public void AnUnknownDependency_CancelsTheJob_AndNamesTheKey()
    {
        using var test = new TestSystem();
        Identifier unknown = Identifier.New();
        var job = new Job(_ => { }) { Dependencies = [unknown] };

        test.Scheduler.Schedule(job);

        // Told before Schedule returns
        JobState state = test.Ended(job);
        state.Status.Should().Be(JobStatus.Cancelled);
        state.CancelReasons.Should().Be(JobCancelReasons.UnknownDependency);
        state.Cause.Should().Be(unknown);
    }

    [Fact]
    public void TwoLiveJobs_CannotShareAnIdentifier()
    {
        using var test = new TestSystem();
        var job = new Job(_ => { });
        test.Scheduler.Schedule(job);

        test.Scheduler.Invoking(scheduler => scheduler.Schedule(job)).Should().Throw<InvalidOperationException>();

        test.WaitAll();
        test.Scheduler.Invoking(scheduler => scheduler.Schedule(job)).Should().NotThrow("the first one has ended");
        test.WaitAll();
    }

    [Fact]
    public void WaitingInsideAJob_RunsOtherJobs_InsteadOfBlocking()
    {
        // One thread: the outer job waits for a job that only it can run
        using var test = new TestSystem(threads: 1);
        bool innerRan = false;
        var outer = new Job(context =>
        {
            var inner = new Job(_ => innerRan = true);
            test.Scheduler.Schedule(inner);
            test.Scheduler.WaitFor(inner.UID, TestSystem.Timeout).Should().BeTrue();
        });

        test.Scheduler.Schedule(outer);
        test.WaitAll();

        innerRan.Should().BeTrue();
        test.Ended(outer).Status.Should().Be(JobStatus.Completed);
    }

    [Fact]
    public void Jobs_RunInTheScopeOfTheEngine()
    {
        IEngineInstance engine = Stub.Engine();
        using var test = new TestSystem(threads: 1, engine: engine);
        IEngineInstance? seen = null;
        var job = new Job(_ => seen = EngineScope.Current);

        test.Scheduler.Schedule(job);
        test.WaitAll();

        seen.Should().BeSameAs(engine);
    }

    [Fact]
    public void TheContext_NamesTheJobAndTheScheduler()
    {
        using var test = new TestSystem();
        IJobContext? seen = null;
        var job = new Job(context => seen = context);

        test.Scheduler.Schedule(job);
        test.WaitAll();

        seen!.Job.Should().BeSameAs(job);
        seen.Sender.Should().BeSameAs(test.Scheduler);
        seen.CancellationToken.IsCancellationRequested.Should().BeFalse();
    }

    [Fact]
    public void Reset_CancelsWhatHasNotStarted_AndTellsTheRunningToStop()
    {
        using var test = new TestSystem(threads: 1);
        using var started = new ManualResetEventSlim();
        var running = new Job(context =>
        {
            started.Set();
            while (!context.CancellationToken.IsCancellationRequested) Thread.Sleep(1);
        });
        var waiting = new Job(_ => { }) { Dependencies = [running.UID] };

        test.Scheduler.Schedule([running, waiting]);
        started.Wait(TimeSpan.FromSeconds(TestSystem.Timeout)).Should().BeTrue();
        test.Scheduler.Reset();

        test.Ended(running).Status.Should().Be(JobStatus.Completed, "it stopped by itself, as it was told");
        test.Ended(waiting).CancelReasons.Should().HaveFlag(JobCancelReasons.Reset);
        test.Scheduler.IsRunning.Should().BeFalse();
        test.Scheduler.GetState(waiting.UID).Status.Should().Be(JobStatus.Unknown, "a reset forgets what had ended");
        test.Scheduler.GetState(running.UID).Status.Should().Be(JobStatus.Completed, "it ended after the reset");
    }

    [Fact]
    public void Dispose_CancelsTheJobsLeft()
    {
        var test = new TestSystem();
        var a = new Job(_ => { });
        var b = new Job(_ => { }) { Dependencies = [a.UID] };
        test.Scheduler.Schedule([a, b]);

        test.Dispose();

        test.AllEnded.Should().HaveCount(2).And.OnlyContain(state =>
            state.Status == JobStatus.Cancelled && state.CancelReasons.HasFlag(JobCancelReasons.Reset));
        test.Scheduler.Invoking(scheduler => scheduler.Schedule(a)).Should().Throw<ObjectDisposedException>();
        test.Invoking(it => it.Dispose()).Should().NotThrow();
    }

    [Fact]
    public void AThrowingHandlerOfEnded_IsReported_AndTheSystemGoesOn()
    {
        using var test = new TestSystem(threads: 1);
        test.System.Ended += _ => throw new InvalidOperationException("handler");
        var job = new Job(_ => { });

        test.Scheduler.Schedule(job);
        test.WaitAll();

        test.Ended(job).Status.Should().Be(JobStatus.Completed);
        test.System.Catcher.Failures.Should().ContainSingle(failure => failure.Exception!.Message == "handler");
    }
}
