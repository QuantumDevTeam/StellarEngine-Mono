namespace Stellar.JobSystem.Tests;

public class JobSystemModuleTests
{
    [Fact]
    public void TheAssemblyIsTheModule() =>
        typeof(JobSystemModule).Assembly.GetName().Name.Should().Be(JobSystemModule.Id);
}
