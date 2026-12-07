using Stellar.Core.Settings;
using Stellar.Kernel.Configuration;
using Stellar.Kernel.Settings;

namespace Stellar.JobSystem.Tests;

public sealed class JobSystemSettingsTests
{
    [Fact]
    public void Settings_AreRead_AndBadOnesAreTold()
    {
        var settings = OptionReader.Read<JobSystemSettings>(new RuntimeConfiguration
        {
            Settings = new Dictionary<string, string> { ["threads"] = "6", ["Batch"] = "0", ["History"] = "-1" }
        });

        settings.Threads.Should().Be(6u);
        settings.Batch.Should().Be(0u, "0 is a uint: the native default");
        settings.History.Should().Be(0u);
        settings.Problems.Should().ContainSingle(problem => problem.StartsWith("History"));

        OptionReader.Read<JobSystemSettings>(new RuntimeConfiguration()).Threads
            .Should().Be((uint)JobSystem.DefaultThreadCount);
    }
}
