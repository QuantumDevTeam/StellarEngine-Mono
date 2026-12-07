using Stellar.Kernel.JobSystem;

namespace Stellar.JobSystem.Tests;

public sealed class QueueAndPoolTests
{
    [Fact]
    public void TryDequeue_TakesAJobThatHasNotStarted_AndItsDependentsAreCancelled()
    {
        using var test = new TestSystem();
        var job = new Job(_ => { });
        var dependent = new Job(_ => { }) { Dependencies = [job.UID] };
        test.Scheduler.Schedule([job, dependent]);
        test.System.Queue.JobCount.Should().Be(1, "the dependent is not ready");

        test.System.Queue.TryDequeue(out IJob taken).Should().BeTrue();

        taken.Should().BeSameAs(job);
        test.System.Queue.IsEmpty.Should().BeTrue();
        test.Scheduler.GetState(job.UID).CancelReasons.Should().Be(JobCancelReasons.Taken);
        test.Ended(dependent).CancelReasons.Should().Be(JobCancelReasons.DependencyCancelled | JobCancelReasons.Taken);
        test.System.Queue.TryDequeue(out _).Should().BeFalse();
    }

    [Fact]
    public void Enqueue_SkipsThePlanner()
    {
        using var test = new TestSystem();
        bool ran = false;
        // Would be cancelled by the planner: nobody knows this dependency
        var job = new Job(_ => ran = true) { Dependencies = [Kernel.Identifier.New()] };

        test.System.Queue.Enqueue(job);
        test.WaitAll();

        ran.Should().BeTrue();
    }

    [Fact]
    public void Clear_CancelsTheReadyJobs()
    {
        using var test = new TestSystem();
        var job = new Job(_ => { });
        test.Scheduler.Schedule(job);

        test.System.Queue.Clear();

        test.Ended(job).CancelReasons.Should().Be(JobCancelReasons.Cleared);
        test.System.PendingCount.Should().Be(0);
    }

    [Fact]
    public void Resize_ChangesTheThreads_AndKeepsTheQueue()
    {
        using var test = new TestSystem(2);
        test.System.Pool.Resize(3);
        test.System.Pool.ThreadCount.Should().Be(3);

        test.System.Pool.Stop();
        test.System.Pool.ThreadCount.Should().Be(0);
        test.System.Pool.IsRunning.Should().BeFalse();

        bool ran = false;
        test.Scheduler.Schedule(new Job(_ => ran = true));
        ran.Should().BeFalse("no thread takes it");
        test.System.Pool.Start(1);
        test.WaitAll();
        ran.Should().BeTrue();

        test.System.Pool.Invoking(pool => pool.Start(0)).Should().Throw<ArgumentOutOfRangeException>();
    }

    [Fact]
    public async Task StartAsync_CompletesWhenTheSchedulerStops()
    {
        using var test = new TestSystem();
        Task running = test.Scheduler.StartAsync();

        SpinWait.SpinUntil(() => test.Scheduler.IsRunning, TimeSpan.FromSeconds(TestSystem.Timeout)).Should().BeTrue();
        test.System.Pool.ThreadCount.Should().Be(0, "the pool is left as it is");
        running.IsCompleted.Should().BeFalse();

        test.Scheduler.Stop();
        (await Task.WhenAny(running, Task.Delay(TimeSpan.FromSeconds(TestSystem.Timeout)))).Should().BeSameAs(running);
    }

    [Fact]
    public void Run_MakesTheCallerAWorker_UntilStop()
    {
        using var test = new TestSystem();
        int runner = 0;
        var thread = new Thread(() =>
        {
            runner = Environment.CurrentManagedThreadId;
            test.Scheduler.Run();
        });
        thread.Start();

        int ranOn = 0;
        var job = new Job(_ => ranOn = Environment.CurrentManagedThreadId);
        test.Scheduler.Schedule(job);
        SpinWait.SpinUntil(() => ranOn != 0, TimeSpan.FromSeconds(TestSystem.Timeout)).Should().BeTrue();

        test.Scheduler.Stop();
        thread.Join(TimeSpan.FromSeconds(TestSystem.Timeout)).Should().BeTrue();
        ranOn.Should().Be(runner);
    }
}
