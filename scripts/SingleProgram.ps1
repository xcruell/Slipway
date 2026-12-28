# Packs a program folder into its launcher, so that one file is enough. EmbeddedProgram.cpp unpacks it.
Add-Type -TypeDefinition @'
using System;
using System.ComponentModel;
using System.IO;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;

public static class SingleProgram
{
    [DllImport("cabinet.dll", SetLastError = true)]
    static extern bool CreateCompressor(uint algorithm, IntPtr allocation, out IntPtr handle);
    [DllImport("cabinet.dll", SetLastError = true)]
    static extern bool SetCompressorInformation(IntPtr handle, int kind, ref uint value, UIntPtr size);
    [DllImport("cabinet.dll", SetLastError = true)]
    static extern bool Compress(IntPtr handle, byte[] data, UIntPtr size, byte[] result, UIntPtr resultSize, out UIntPtr written);
    [DllImport("cabinet.dll", SetLastError = true)]
    static extern bool CloseCompressor(IntPtr handle);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    static extern IntPtr BeginUpdateResource(string file, bool deleteOthers);
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern bool UpdateResource(IntPtr update, IntPtr type, IntPtr name, ushort language, byte[] data, uint size);
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern bool EndUpdateResource(IntPtr update, bool discard);

    static void Check(bool succeeded)
    {
        if (!succeeded) throw new Win32Exception(Marshal.GetLastWin32Error());
    }

    static byte[] Join(string folder)
    {
        var stream = new MemoryStream();
        var writer = new BinaryWriter(stream);
        var files = Directory.GetFiles(folder, "*", SearchOption.AllDirectories);
        Array.Sort(files, StringComparer.Ordinal);
        foreach (var file in files)
        {
            var name = file.Substring(folder.TrimEnd('\\').Length + 1);
            var content = File.ReadAllBytes(file);
            writer.Write((uint)name.Length);
            writer.Write((ulong)content.Length);
            writer.Write(Encoding.Unicode.GetBytes(name));
            writer.Write(content);
        }
        return stream.ToArray();
    }

    static byte[] Pack(byte[] data)
    {
        const uint Lzms = 5;
        const int BlockSize = 1;
        IntPtr compressor;
        Check(CreateCompressor(Lzms, IntPtr.Zero, out compressor));
        try
        {
            // Everything in one block, which makes the result clearly smaller.
            uint size = 64 * 1024 * 1024;
            Check(SetCompressorInformation(compressor, BlockSize, ref size, new UIntPtr(4)));
            var result = new byte[data.Length + 1024 * 1024];
            UIntPtr written;
            Check(Compress(compressor, data, new UIntPtr((uint)data.Length), result, new UIntPtr((uint)result.Length), out written));
            Array.Resize(ref result, (int)written.ToUInt32());
            return result;
        }
        finally { CloseCompressor(compressor); }
    }

    public static void Create(string folder, string version, string program)
    {
        var data = Pack(Join(folder));
        string hash;
        using (var sha = SHA256.Create()) hash = BitConverter.ToString(sha.ComputeHash(data), 0, 4).Replace("-", "").ToLowerInvariant();
        var id = Encoding.Unicode.GetBytes(version + "-" + hash);

        var update = BeginUpdateResource(program, false);
        Check(update != IntPtr.Zero);
        var rawData = new IntPtr(10);
        Check(UpdateResource(update, rawData, new IntPtr(1000), 0, data, (uint)data.Length));
        Check(UpdateResource(update, rawData, new IntPtr(1001), 0, id, (uint)id.Length));
        Check(EndUpdateResource(update, false));
    }
}
'@

function New-SingleProgram([string]$Folder, [string]$Launcher, [string]$Version, [string]$Program) {
    Copy-Item $Launcher $Program
    [SingleProgram]::Create($Folder, $Version, $Program)
}
