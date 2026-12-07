using Stellar.Core.Settings;
using Stellar.Kernel.Configuration;
using Stellar.Kernel.EntryPoint;
using Stellar.Kernel.JobSystem;
using Stellar.Kernel.LoggingSystem;
using Stellar.Kernel.Services;

namespace Stellar.JobSystem;

/// <summary>
/// Starts the job system of the engine and publishes it as <see cref="IJobSystem"/>. Its threads run beside the main
/// loop until the engine stops.
/// </summary>
/// <param name="configuration">The configuration of the application (<see cref="JobSystemSettings"/>).</param>
[StellarEntryPoint]
public sealed class JobSystemEntryPoint(RuntimeConfiguration configuration)
    : StellarEntryPoint(JobSystemModule.Id, configuration)
{
    private IServiceCatalog? _services;
    private JobSystem? _system;

    /// <inheritdoc />
    public override int Run<TContext>(ref readonly TContext context)
    {
        if (context.Services is not { } services || context.Engine is not { } engine) return 1;

        var settings = OptionReader.Read<JobSystemSettings>(RuntimeConfiguration);
        _system = new JobSystem((int)settings.Batch, (int)settings.History, engine, context.Failures);
        _system.Pool.Start((int)settings.Threads);
        _services = services;

        services.Set<IJobSystem>(_system);

        context.Logger?.Info($"Job system started: {_system.Pool.ThreadCount} thread(s)");
        foreach (string problem in settings.Problems) context.Logger?.Warning(problem);
        return 0;
    }

    private void Withdraw()
    {
        if (_services is not { } services) return;
        _services = null;

        // Another module may have put its own there since
        if (ReferenceEquals(services.Find<IJobSystem>(), _system)) services.Remove<IJobSystem>();
    }

    /// <inheritdoc />
    /// <remarks>The threads finish what they run; the jobs left are cancelled when the module is disposed.</remarks>
    public override void RequestStop<TContext>(ref readonly TContext context)
    {
        Withdraw();
        _system?.Scheduler.Stop();
    }

    /// <inheritdoc />
    public override void Dispose()
    {
        Withdraw();
        _system?.Dispose();
        _system = null;
    }
}
