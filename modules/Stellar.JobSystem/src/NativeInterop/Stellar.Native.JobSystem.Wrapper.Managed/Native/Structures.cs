using System.Runtime.InteropServices;

using Stellar.Kernel;
using Stellar.Kernel.Interop;
using Stellar.Kernel.JobSystem;

namespace Stellar.JobSystem.Native;

/// <summary>
/// <c>StellarJobDesc</c> of JobSystem/Abi of the kernel. <see cref="Identifier"/> has the layout of <c>StellarUid</c>.
/// </summary>
[StructLayout(LayoutKind.Sequential)]
internal unsafe struct NativeJobDesc
{
    public uint Size;
    public int Priority;
    public Identifier Key;
    public uint Count;
    public uint Grain;
    public delegate* unmanaged[Cdecl]<nint, uint, uint, NativeResult> Execute;
    public delegate* unmanaged[Cdecl]<nint, NativeJobResult*, void> Finished;
    public nint Data;
    public Identifier* Dependencies;
    public uint DependencyCount;
    public uint Reserved;
}

/// <summary>
/// <c>StellarJobResult</c> of JobSystem/Abi of the kernel.
/// </summary>
[StructLayout(LayoutKind.Sequential)]
internal unsafe struct NativeJobResult
{
    public Identifier Key;
    public JobStatus Status;
    public JobCancelReasons CancelReasons;
    public Identifier Cause;
    public NativeResult Code;
    public uint Reserved;
    public byte* MessageData;
    public nuint MessageSize;

    public readonly string? Message => MessageData == null || MessageSize == 0
        ? null
        : System.Text.Encoding.UTF8.GetString(MessageData, checked((int)MessageSize));
}

/// <summary>
/// <c>StellarJobSystemDesc</c> of JobSystem/Abi of the kernel.
/// </summary>
[StructLayout(LayoutKind.Sequential)]
internal struct NativeJobSystemDesc
{
    public uint Size;
    public uint Batch;
    public uint History;
    public uint Reserved;
}
