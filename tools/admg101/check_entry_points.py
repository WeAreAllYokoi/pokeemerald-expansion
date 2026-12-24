"""Check that every function in the game can be hooked by name.

A mod hooks a function where its code starts, so the function needs code of its own and every caller has to go there.
The build stops when:

- the compiler folded a function into a caller (its own report, written beside each object as .folded),
- a C object has no such report, so nothing says what was folded there,
- the compiler made a changed copy of a function (.part, .isra or .constprop), which callers use instead, or
- a header defines a function as static, which gives each file that includes it a separate copy.

FORCED_INTO_CALLERS lists the functions the source itself folds with always_inline, each with the reason. Prefer a normal
function to adding one here: a mod can't hook a function on this list.

python3 -B tools/admg101/check_entry_points.py --nm <nm> <elf> <folder with the objects>
"""

import argparse
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
COPIED = "its caller, DecodeInstructions, runs from a copy in fast RAM, where a call would go to the wrong address"
SUBSTRUCT = "only works out an address inside a Pokémon; hook GetBoxMonData2, GetBoxMonData3 or SetBoxMonData"
FORCED_INTO_CALLERS = {
    "Copy16": COPIED,
    "Fill16": COPIED,
    "GetSubstruct0": SUBSTRUCT,
    "GetSubstruct1": SUBSTRUCT,
    "GetSubstruct2": SUBSTRUCT,
    "GetSubstruct3": SUBSTRUCT,
}
FOLDED = re.compile(r"^(\S+?):\d+:\d+: optimized:\s+Inlin(?:ed|ing) ([\w.]+)/\d+ into ([\w.]+)/\d+", re.M)
CHANGED_COPY = re.compile(r"^\w+\.(?:part|isra|constprop)\.\d+(?:\.\w+)*$")
COMMENT = re.compile(r"//[^\n]*|/\*.*?\*/", re.S)
HEADER_FUNCTION = re.compile(r"^[^;{}=#\n]*?\bstatic\s+(?!ALWAYS_INLINE)[^;{}=()]*?\b(\w+)\([^;{}]*\)\s*\{", re.M)


def folded(reports):
    """Each function folded without being on the list, with one place it happened."""
    found = {}
    for text in reports:
        for file, name, caller in FOLDED.findall(text):
            if name not in FORCED_INTO_CALLERS:
                found.setdefault(name, f"{file}: {name} is folded into {caller}, so a hook on it misses that call")
    return [found[name] for name in sorted(found)]


def c_objects(objects, sources):
    """The objects in one folder that were compiled from a C file at the same place in the other."""
    return sorted(o for o in objects.rglob("*.o") if (sources / o.relative_to(objects)).with_suffix(".c").exists())


def without_report(objects):
    """The objects that have no .folded file beside them."""
    return [
        f"{path.stem}.c was compiled without a report of what was folded; delete {path.name} and build again"
        for path in objects
        if not path.with_suffix(".folded").exists()
    ]


def changed_copies(symbols):
    """The compiler-made copies among the names nm prints."""
    names = {line.split()[-1] for line in symbols.splitlines() if line.strip()}
    return [
        f"{name} is a copy the compiler made of {name.split('.')[0]}, so a hook on {name.split('.')[0]} misses its calls"
        for name in sorted(names)
        if CHANGED_COPY.match(name)
    ]


def blank(comment):
    """A comment's line breaks only, so what follows keeps its line number."""
    return "\n" * comment[0].count("\n")


def header_copies(headers):
    """Static functions defined in headers, given as (path, text) pairs."""
    return [
        f"{path}:{text.count(chr(10), 0, match.start()) + 1}: {match[1]} is static in a header, so each file has its own "
        "copy; define it with SHARED_INLINE"
        for path, text in ((path, COMMENT.sub(blank, text)) for path, text in headers)
        for match in HEADER_FUNCTION.finditer(text)
    ]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--nm", required=True)
    parser.add_argument("elf")
    parser.add_argument("objects")
    args = parser.parse_args()

    objects = c_objects(Path(args.objects, "src"), ROOT / "src")
    if not objects:
        sys.exit(f"check_entry_points: no objects in {args.objects}/src, so nothing could be checked")
    reports = [r.read_text(encoding="utf-8") for r in (o.with_suffix(".folded") for o in objects) if r.exists()]
    symbols = subprocess.run([args.nm, args.elf], capture_output=True, text=True, check=True).stdout
    include = ROOT / "include"
    headers = [
        (path.relative_to(ROOT).as_posix(), path.read_text(encoding="utf-8", errors="replace"))
        for path in sorted(include.rglob("*.h"))
        if "test" not in path.relative_to(include).parts
    ]
    problems = without_report(objects) + folded(reports) + changed_copies(symbols) + header_copies(headers)
    for problem in problems:
        print(problem, file=sys.stderr)
    if problems:
        sys.exit(f"check_entry_points: {len(problems)} problems, listed above, would keep a mod's hook from every call")


if __name__ == "__main__":
    main()
