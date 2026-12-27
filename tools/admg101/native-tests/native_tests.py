"""Run upstream's test suite natively: recompile the test ELF with GBARecomp and run it in ADMG-101's runtime.

Stock mGBA has no memory at 0x10000000, where this fork keeps its heap, parties and save blocks, so upstream's tests
can't run there. Build the test ELF first (`make pokeemerald-test.elf`), then:

    python native_tests.py prepare --admg <ADMG-101 checkout> --template <recipe .toml> --template-elf <its ELF>
        --elf pokeemerald-test.elf
    python native_tests.py run [test/battle/weather/rain.c ...]

`prepare` needs a .NET SDK and about 20 GB of memory, and takes several minutes. A second `prepare` waits for the
first one's compile to finish. `run` without files runs the whole suite. Everything is written under --work (default
build/native-tests).
"""

import argparse
import collections
import concurrent.futures
import contextlib
import importlib.util
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import zlib
from pathlib import Path

if os.name == "nt":
    import msvcrt
else:
    import fcntl

HERE = Path(__file__).resolve().parent
FORK = HERE.parents[2]
ROM_START, ROM_END = 0x08000000, 0x0A000000
ROMX_START = 0x40000000
TEST_MACRO = re.compile(r"^(?:[A-Z_]*BATTLE_TEST|TEST|ASSUMPTIONS)\b", re.M)
ANSI = re.compile(r"\x1b\[[0-9;]*m")
BLOCK_COMMENT = re.compile(r"/\*.*?\*/", re.S)
# The runner's result lines, such as ":PPASS" and ":FFAIL".
# ":N" and ":L" give the test's name and line (test/test_runner.c).
RESULT = re.compile(r"^:([A-Z])([A-Z_]+)")


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def rom_image(elf):
    """The cartridge image: every loaded segment at its ROM address, as `objcopy -O binary` writes it."""
    parts = [s for s in elf.segments if s["type"] == 1 and s["filesz"] and ROM_START <= s["paddr"] < ROM_END]
    image = bytearray(max(s["paddr"] + s["filesz"] for s in parts) - ROM_START)
    for s in parts:
        at = s["paddr"] - ROM_START
        image[at : at + s["filesz"]] = elf.raw[s["offset"] : s["offset"] + s["filesz"]]
    return image


def extended_rom(cartridge, data):
    """An extended ROM holding both, in the format tools/admgext/admgext.c describes. The recompiler reads its data."""
    cartridge = bytes(cartridge).ljust(ROM_END - ROM_START, b"\xff")
    start = len(cartridge) + 0x10000
    segment = struct.pack("<4I", ROMX_START, len(data), start, 1)
    header = struct.pack("<8s2H2I12x", b"ADMGEXT1", 1, 1, zlib.crc32(cartridge), 0)
    header = struct.pack("<8s2H2I12x", b"ADMGEXT1", 1, 1, zlib.crc32(cartridge), zlib.crc32(header + segment))
    return (cartridge + header + segment).ljust(start, b"\0") + data


def symbol(elf, name, kind=None):
    found = {s["value"] for s in elf.symbols if s["name"] == name and (kind is None or s["kind"] == kind)}
    if len(found) != 1:
        raise SystemExit(f"one symbol required: {name}, found {len(found)}")
    return found.pop()


def thumb_bl_target(code, at, address):
    first, second = int.from_bytes(code[at : at + 2], "little"), int.from_bytes(code[at + 2 : at + 4], "little")
    if first >> 11 != 0b11110 or second >> 11 != 0b11111:
        return None
    offset = (first & 0x7FF) << 12 | (second & 0x7FF) << 1
    return address + at + 4 + (offset - 0x800000 if offset & 0x400000 else offset)


def only(matches, what):
    if len(matches) != 1:
        raise SystemExit(f"one {what} required, found {len(matches)}")
    return matches[0]


def test_hooks(elf):
    """The landing pad and hooks the runner's non-returning exits need natively."""
    main, loop = symbol(elf, "AgbMain", 2) & ~1, symbol(elf, "AgbMainLoop", 2) & ~1
    code = elf.code("AgbMain")
    pad = only([i for i in range(0, len(code) - 3, 2) if thumb_bl_target(code, i, main) == loop], "AgbMainLoop call")
    jump, jump_code = symbol(elf, "JumpToAgbMainLoop", 2) & ~1, elf.code("JumpToAgbMainLoop")
    bx = only(
        [i for i in range(4, len(jump_code) - 3, 4) if int.from_bytes(jump_code[i : i + 4], "little") == 0xE12FFF10],
        "bx in JumpToAgbMainLoop",
    )
    leave, leave_code = symbol(elf, "MgbaExit_", 2) & ~1, elf.code("MgbaExit_")
    swi = only(
        [i for i in range(0, len(leave_code) - 1, 2) if int.from_bytes(leave_code[i : i + 2], "little") == 0xDF03],
        "swi 0x3 in MgbaExit_",
    )
    return (
        pad,
        f"""
# A failed test leaves by reloading sp and branching to AgbMainLoop. As a call it would never return and the host stack
# would grow with every failure, so it unwinds to AgbMain's call of AgbMainLoop instead.
[[patches.hook]]
func = "JumpToAgbMainLoop"
before_address = 0x{jump + bx:08X}
text = "Recomp.IndirectJump(ctx, 0x{main + pad:08X}u); return;"

# The runner ends with swi 0x3 and its exit code in r0, which mGBA's rom-test reports. The host takes the code here.
[[patches.hook]]
func = "MgbaExit_"
before_address = 0x{leave + swi:08X}
text = "global::NativeTests.Runner.Exit(ctx.R0);"
""",
    )


def derive_config(args, admg, work, elf):
    """Derive the recompiler config with ADMG-101's own tool, then add what only the test ELF needs."""
    derive = load(admg / "tools/recipe/derive_recomp_config.py", "derive_recomp_config")
    base_elf = derive.Elf

    class TestElf(base_elf):
        """The test link adds an IWRAM segment that isn't loaded from the ROM. The manual-function rule needs the one
        that is."""

        def __init__(self, path):
            super().__init__(path)
            self.segments = [s for s in self.segments if s["vaddr"] != 0x03000000 or s["paddr"] >= ROM_START]

    derive.Elf = TestElf
    present = {s["name"] for s in elf.symbols}
    text = args.template.read_text(encoding="utf-8")

    def keep_present(match):
        names = re.findall(r'"([^"]+)"', match[2])
        gone = [n for n in names if n not in present]
        if gone:
            print("not in the test ELF, left out of", match[1] + ":", ", ".join(gone))
        return f"{match[1]} = [" + ", ".join(f'"{n}"' for n in names if n in present) + "]"

    text = re.sub(r"^(noreturn_funcs) = \[(.*)\]$", keep_present, text, flags=re.M)
    template, relocatable = work / "template.toml", work / "relocatable.txt"
    template.write_text(text, encoding="utf-8", newline="\n")
    relocatable.write_text("", encoding="utf-8")
    derived = Path(tempfile.mkdtemp(prefix="derived-", dir=work)) / "config"
    argv = ["derive", "--template", template, "--previous-elf", args.template_elf, "--elf", args.elf]
    argv += ["--rom", work / "test.admgrom", "--generated", work / "generated", "--relocatable", relocatable]
    # GetConfigInternal has a jump table only in test builds, so no game's recipe lists it.
    argv += ["--output", derived] + [x for name in ["GetConfigInternal", *args.add] for x in ("--add", name)]
    argv += [x for name in args.add_thumb for x in ("--add-thumb", name)]
    argv += ["--drop-unresolved"] if args.drop_unresolved else []
    sys.argv = [str(a) for a in argv]
    derive.main()

    pad, hooks = test_hooks(elf)
    tests = elf.section("tests")
    text = (derived / "target.toml").read_text(encoding="utf-8")
    text = re.sub(r"^relocatable_symbols = .*\n", "", text, flags=re.M)  # the test link has no relocations
    text = re.sub(r"^text_size = .*$", f"text_size = {tests['addr'] + tests['size'] - ROM_START}", text, flags=re.M)
    text = re.sub(
        r"^landing_pads = \[(.*)\]$",
        lambda m: f'landing_pads = [{m[1]}{", " if m[1] else ""}{{ func = "AgbMain", offsets = [{pad}] }}]',
        text,
        flags=re.M,
    )
    config = work / "target.toml"
    config.write_text(text + hooks, encoding="utf-8", newline="\n")
    return config


def build_environment():
    """The environment for the .NET builds, whatever the caller's asks for."""
    # The shared compiler server would keep its memory after the build ends.
    settings = {"UseSharedCompilation": "false"}
    # The compiler asks for server garbage collection, which can use several heaps. This gives it one, collected in the
    # foreground, and drops a caller's memory conservation. A compile with that and background collection was still
    # running after 55 minutes.
    settings |= {"DOTNET_gcServer": "0", "DOTNET_gcConcurrent": "0", "DOTNET_GCConserveMemory": "0"}
    # Windows ignores case in these names and Python lists them in capitals, so a plain merge could hold one twice.
    names = {name.upper() for name in settings}
    return {name: value for name, value in os.environ.items() if name.upper() not in names} | settings


def try_lock(file):
    """Lock the open file without waiting. The system unlocks it when this process ends, however it ends."""
    try:
        if os.name == "nt":
            file.seek(0)
            msvcrt.locking(file.fileno(), msvcrt.LK_NBLCK, 1)
        else:
            fcntl.flock(file, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except (BlockingIOError, PermissionError):  # what Linux and Windows raise for a held lock
        return False
    return True


@contextlib.contextmanager
def only_compile():
    """Wait until none of this user's other `prepare` runs is compiling: two at once can use up a computer's memory.

    Windows and WSL have separate temporary folders, so a compile in one doesn't hold back a compile in the other.
    Killing `prepare` alone unlocks the file while its compile goes on.
    """
    user = "" if os.name == "nt" else f"-{os.getuid()}"  # Windows gives each user a temporary folder
    path = Path(tempfile.gettempdir()) / f"admg101-native-tests{user}.lock"
    with path.open("ab") as file:
        if not try_lock(file):
            print(f"Another native test build is compiling. Waiting for it to finish (it holds {path}).", flush=True)
            while not try_lock(file):
                time.sleep(2)
        yield


def prepare(args):
    admg, work = args.admg.resolve(), args.work.resolve()
    args.elf, args.template_elf = args.elf.resolve(), args.template_elf.resolve()
    work.mkdir(parents=True, exist_ok=True)
    # Until this finishes, `run` has no host to start, so it can't run an older one on the new test ROM.
    host = work / "host"
    if (host / "bin").exists():
        shutil.rmtree(host / "bin")
    elf = load(admg / "scripts/target_elf.py", "target_elf").Elf(args.elf)
    rom = rom_image(elf)
    for name, value in (("gTestRunnerHeadless", 1), ("gTestRunnerSkipIsFail", 0)):
        rom[symbol(elf, name) - ROM_START] = value
    (work / "test.gba").write_bytes(rom)
    # The host maps the extended ROM's data from a file of its own
    romx = b"".join(elf.raw[s["offset"] : s["offset"] + s["size"]] for s in elf.sections if s["name"] == ".romx")
    (work / "romx.bin").write_bytes(romx)
    (work / "test.admgrom").write_bytes(extended_rom(rom, romx) if romx else rom)
    (work / "argv-offset.txt").write_text(str(symbol(elf, "gTestRunnerArgv") - ROM_START), encoding="utf-8")
    config = derive_config(args, admg, work, elf)
    generated = work / "generated"
    for old in generated.glob("*.cs") if generated.exists() else ():
        old.unlink()
    recompiler = admg / "gbarecomp/src/GBARecomp/GBARecomp.csproj"
    subprocess.run(
        ["dotnet", "run", "-c", "Release", "--project", recompiler, "--", config, "--manifest", work / "coverage.json"],
        check=True,
        cwd=work,
        env=build_environment(),
    )
    # Built from a copy, so the project's own build folders stay out of the source tree.
    shutil.copytree(HERE / "host", host, dirs_exist_ok=True)
    command = ["dotnet", "build", host / "NativeTests.csproj", "-c", "Release", "-nologo", "-v", "q"]
    with only_compile():
        subprocess.run(
            [*command, f"-p:AdmgRoot={admg}", f"-p:Generated={generated}"], check=True, env=build_environment()
        )
    return 0


def run_file(work, name, seconds):
    """Run one test file in its own process, with the runner's filter set to it."""
    rom = bytearray((work / "test.gba").read_bytes())
    at = int((work / "argv-offset.txt").read_text(encoding="utf-8"))
    rom[at : at + 256] = name.encode().ljust(256, b"\0")
    started = time.monotonic()
    with tempfile.TemporaryDirectory(dir=work, ignore_cleanup_errors=True) as folder:
        (Path(folder) / "test.gba").write_bytes(rom)
        host = work / "host/bin/Release/net10.0" / ("NativeTests.exe" if os.name == "nt" else "NativeTests")
        done = subprocess.run(
            [host, Path(folder) / "test.gba", Path(folder) / "data", str(seconds), work / "romx.bin"],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
        )
    out = ANSI.sub("", done.stdout)
    log = work / "out" / (name.removesuffix(".c").replace("/", "__") + ".txt")
    log.write_text(out + "\n--- host ---\n" + done.stderr, encoding="utf-8")
    counts = collections.Counter(m[2] for line in out.splitlines() if (m := RESULT.match(line)) and m[1] not in "NL")
    return name, done.returncode, time.monotonic() - started, counts, log


def run(args):
    work = args.work.resolve()
    (work / "out").mkdir(exist_ok=True)
    files = [f.replace("\\", "/") for f in args.files] or sorted(
        p.relative_to(FORK).as_posix()
        for p in (FORK / "test").rglob("*.c")
        if TEST_MACRO.search(BLOCK_COMMENT.sub("", p.read_text(encoding="utf-8")))
    )
    total, bad = collections.Counter(), []
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for n, result in enumerate(pool.map(lambda f: run_file(work, f, args.seconds), files), 1):
            name, code, seconds, counts, log = result
            total += counts
            if code or not counts:  # a name that matches no test exits with 0 and no results
                bad.append(name)
                print(f"exit {code} {name} ({seconds:.0f} s) {dict(counts)} {log}", flush=True)
            if n % 100 == 0:
                print(f"{n}/{len(files)} files", flush=True)
    print(f"{len(files)} files, {len(bad)} not clean; results: {dict(total)}")
    (work / "failed.txt").write_text("".join(f + "\n" for f in bad), encoding="utf-8", newline="\n")
    return 1 if bad else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--work", type=Path, default=FORK / "build/native-tests")
    commands = parser.add_subparsers(dest="command", required=True)
    p = commands.add_parser("prepare", help="recompile the test ELF and build the host")
    p.add_argument("--admg", type=Path, required=True, help="an ADMG-101 checkout")
    p.add_argument("--template", type=Path, required=True, help="the newest recipe's recompiler config")
    p.add_argument("--template-elf", type=Path, required=True, help="the ELF that recipe was made from")
    p.add_argument("--elf", type=Path, required=True, help="the test ELF")
    p.add_argument("--add", action="append", default=[], help="passed to derive_recomp_config.py")
    p.add_argument("--add-thumb", action="append", default=[], help="passed to derive_recomp_config.py")
    p.add_argument("--drop-unresolved", action="store_true", help="passed to derive_recomp_config.py")
    r = commands.add_parser("run", help="run test files, or the whole suite")
    r.add_argument("files", nargs="*")
    r.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 2))
    r.add_argument("--seconds", type=int, default=600, help="limit for one test file")
    args = parser.parse_args()
    if args.command == "prepare":
        return prepare(args)
    return run(args)


if __name__ == "__main__":
    sys.exit(main())
