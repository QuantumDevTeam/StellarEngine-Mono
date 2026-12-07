using System.Reflection;

using Stellar.Kernel.JobSystem;
using Stellar.Kernel.Lifecycle;

namespace Stellar.JobSystem.Tests;

/// <summary>
/// An implementation of a contract that answers with a delegate: the engine is made of contracts only.
/// </summary>
public class Stub
    : DispatchProxy
{
    private Func<string, object?[], object?> _answer = (_, _) => null;

    public static T Of<T>(Func<string, object?[], object?> answer)
        where T : class
    {
        T proxy = Create<T, Stub>();
        ((Stub)(object)proxy)._answer = answer;
        return proxy;
    }

    protected override object? Invoke(MethodInfo? method, object?[]? args)
    {
        return _answer(method!.Name, args ?? []);
    }

    /// <summary>An engine with a name.</summary>
    public static IEngineInstance Engine(string name = "Main")
    {
        return Of<IEngineInstance>((member, _) => member == "get_Name" ? name : null);
    }
}

/// <summary>
/// A system of its own for a test, with what ended remembered; its threads are started only if asked.
/// </summary>
internal sealed class TestSystem
    : IDisposable
{
    // Long enough for a slow machine, short enough that a hang fails the test instead of the run
    public const double Timeout = 20;

    private readonly List<JobState> _ended = [];

    public TestSystem(int threads = 0, IEngineInstance? engine = null)
    {
        System = new JobSystem(engine: engine);
        System.Ended += state =>
        {
            lock (_ended)
            {
                _ended.Add(state);
            }
        };
        if (threads > 0) System.Pool.Start(threads);
    }

    public JobSystem System { get; }

    public JobScheduler Scheduler => System.Scheduler;

    public JobState Ended(Job job)
    {
        lock (_ended)
        {
            return _ended.Single(state => state.Job == job.UID);
        }
    }

    public JobState[] AllEnded
    {
        get
        {
            lock (_ended)
            {
                return _ended.ToArray();
            }
        }
    }

    public void WaitAll()
    {
        System.Scheduler.WaitForCompletion(Timeout).Should().BeTrue("every job should end in time");
    }

    public void Dispose()
    {
        System.Dispose();
    }
}
