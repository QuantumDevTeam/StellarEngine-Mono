namespace Stellar.JobSystem.Native;

/// <summary>
/// The native system, shared by the classes of its parts: the pointers of the parts live as long as it does.
/// </summary>
internal sealed class SystemHandle(nint value)
{
    private nint _value = value;

    /// <summary>
    /// Gets the native system.
    /// </summary>
    /// <exception cref="ObjectDisposedException">The system was disposed.</exception>
    public nint Value => _value != 0 ? _value : throw new ObjectDisposedException(nameof(JobSystem));

    /// <summary>
    /// Returns a pointer of a part, while the system lives.
    /// </summary>
    /// <exception cref="ObjectDisposedException">The system was disposed.</exception>
    public nint Of(nint part)
    {
        return _value != 0 ? part : throw new ObjectDisposedException(nameof(JobSystem));
    }

    /// <summary>
    /// Marks the system as gone.
    /// </summary>
    /// <returns>The native system, or 0 if it was gone already.</returns>
    public nint Close()
    {
        return Interlocked.Exchange(ref _value, 0);
    }
}
