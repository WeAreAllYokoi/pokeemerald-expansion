using System.Security.Cryptography;
using AGBModern;
using LibRecomp;
using RecompiledFuncs;

namespace NativeTests;

/// <summary>
/// Runs upstream's recompiled test runner in ADMG-101's runtime. Its results go to standard output and its exit code is
/// this process's. Arguments: the test ROM, a folder for the run's data, the time limit in seconds, and the
/// extended ROM's data, which is an empty file when the build has none.
/// </summary>
public static class Runner
{
    private const string GameId = "upstream-test-runner";

    /// <summary>Where the fork's linker scripts put the extended ROM (ROMX).</summary>
    private const uint ExtendedRomStart = 0x40000000;

    /// <summary>Called just before the runner's <c>swi 0x3</c>, with its exit code.</summary>
    public static void Exit(uint code)
    {
        Console.Out.Flush();
        Environment.Exit((int)code);
    }

    public static int Main(string[] args)
    {
        string rom = Path.GetFullPath(args[0]), data = Path.GetFullPath(args[1]);
        var limit = TimeSpan.FromSeconds(int.Parse(args[2]));
        Directory.CreateDirectory(data);

        GuestLog.AcceptMgbaDebugOutput = true;
        GuestLog.MessageLogged += (_, text) => Console.WriteLine(text);

        Recomp.RegisterConfigPath(data);
        string sha1 = Convert.ToHexStringLower(SHA1.HashData(File.ReadAllBytes(rom)));
        Recomp.RegisterGame(
            new GameEntry(GameId, GameId, "POKEMON EMER", sha1, SaveType.Flash128K, GPIODevices.RTC, Funcs.Init));
        Recomp.RegisterFunctions(Funcs.Table);
        Recomp.RegisterRAMFunctions(Funcs.RAMFunctions);
        int nativeSize = (int)(Data.__native_end - Data.__native_start);
        NativeMemory.Map(Data.__native_start, nativeSize, "platform:native-section");

        string extendedRom = Path.GetFullPath(args[3]);
        if (new FileInfo(extendedRom).Length is var extendedSize && extendedSize > 0)
            NativeMemory.MapImage(ExtendedRomStart, extendedRom, 0, (int)extendedSize, "platform:extended-rom");

        using var failed = new ManualResetEventSlim();
        Recomp.Start(new SemanticVersion(0, 0, 0), message =>
        {
            Console.Error.WriteLine("runtime error: " + message);
            failed.Set();
        });
        if (Recomp.SelectROM(rom, GameId) is var selected && selected != ROMValidationError.Good)
        {
            Console.Error.WriteLine($"ROM not accepted: {selected}");
            return 3;
        }
        if (!Recomp.StartGame(GameId, paced: false))
            return 3;
        if (failed.Wait(limit))
            return 4;
        Console.Error.WriteLine($"no exit after {limit.TotalSeconds} s");
        return 5;
    }
}
