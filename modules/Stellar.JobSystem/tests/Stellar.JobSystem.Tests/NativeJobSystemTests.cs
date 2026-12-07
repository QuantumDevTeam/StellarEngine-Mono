using System.Runtime.InteropServices;

using Stellar.JobSystem.Native;

namespace Stellar.JobSystem.Tests;

public sealed class NativeJobSystemTests
{
    [Fact]
    public void TheStructuresOfTheAbi_HaveTheSizesOfAbiJobsH()
    {
        // static_assert in Kernel/src/Native/Stellar.Native.Kernel/JobSystem/Abi/*.h
        Marshal.SizeOf<NativeJobDesc>().Should().Be(72);
        Marshal.SizeOf<NativeJobResult>().Should().Be(64);
        Marshal.SizeOf<NativeJobSystemDesc>().Should().Be(16);
    }

    [Fact]
    public void TheNativePart_IsLoaded_AndInstancesAreTheirOwn()
    {
        using var first = new JobSystem();
        using var second = new JobSystem();

        first.Scheduler.Schedule(new Job(_ => { }));

        first.PendingCount.Should().Be(1);
        second.PendingCount.Should().Be(0);
        first.Scheduler.WaitForCompletion(TestSystem.Timeout).Should().BeTrue();
    }
}
