using Stellar.Core.EntryPoints;
using Stellar.Core.Services;
using Stellar.Kernel.Configuration;
using Stellar.Kernel.EntryPoint;
using Stellar.Kernel.JobSystem;
using Stellar.Kernel.Services;

namespace Stellar.JobSystem.Tests;

public sealed class EntryPointTests
{
    private readonly ServiceCatalog _services = new();

    private static JobSystemEntryPoint Make(params (string Name, string Value)[] settings)
    {
        return new JobSystemEntryPoint(new RuntimeConfiguration
            { Settings = settings.ToDictionary(it => it.Name, it => it.Value) });
    }

    private static int Run(JobSystemEntryPoint entryPoint, ServiceCatalog services)
    {
        var context = new RunContext(null, services: services, engine: Stub.Engine());
        return entryPoint.Run(in context);
    }

    private static void Stop(JobSystemEntryPoint entryPoint)
    {
        var context = new StopContext(null, StopReason.Regular);
        entryPoint.RequestStop(in context);
        entryPoint.Dispose();
    }

    [Fact]
    public void Run_StartsThePool_AndPublishesIt_AndStop_TakesItBack()
    {
        JobSystemEntryPoint entryPoint = Make(("Threads", "3"));
        Run(entryPoint, _services).Should().Be(0);

        var system = _services.Get<IJobSystem>();
        system.Pool.ThreadCount.Should().Be(3);
        _services.Find<IJobScheduler>().Should()
            .BeNull("the scheduler is a part of the system, not a service of its own");

        bool ran = false;
        var job = new Job(_ => ran = true);
        system.Scheduler.Schedule(job);
        system.Scheduler.WaitForCompletion(TestSystem.Timeout).Should().BeTrue();
        ran.Should().BeTrue();

        Stop(entryPoint);
        _services.Count.Should().Be(0);
    }

    [Fact]
    public void Run_OutsideAnEngine_DoesNotStart_AndStillStops()
    {
        JobSystemEntryPoint entryPoint = Make();
        var nothing = new RunContext(null);
        entryPoint.Run(in nothing).Should().NotBe(0);

        _services.Count.Should().Be(0);
        FluentActions.Invoking(() => Stop(entryPoint)).Should().NotThrow();
    }

    [Fact]
    public void TwoEngines_HaveSystemsOfTheirOwn()
    {
        JobSystemEntryPoint first = Make(("Threads", "1"));
        JobSystemEntryPoint second = Make(("Threads", "1"));
        var other = new ServiceCatalog();
        Run(first, _services);
        Run(second, other);

        other.Get<IJobSystem>().Should().NotBeSameAs(_services.Get<IJobSystem>());
        Stop(first);
        other.Find<IJobSystem>().Should().NotBeNull();
        Stop(second);
    }
}
