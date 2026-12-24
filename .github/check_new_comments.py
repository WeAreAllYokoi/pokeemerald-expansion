#!/usr/bin/env python3
"""Run aislop's comment rules on only the lines a pull request adds.

    python3 .github/check_new_comments.py <base>

aislop reports comments that repeat the code only when they are at least 2% of a file's lines. Most files here are so long
that a few new ones never reach that. This copies the added lines of each changed file, with one line around them, to a
temporary folder and scans that, so the 2% is of the change.

In C, aislop looks only for short `//` comments that repeat the code. It runs the other two rules on Python.
"""

import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path

RULES = {"ai-slop/trivial-comment", "ai-slop/narrative-comment", "ai-slop/meta-comment"}
SOURCES = ("*.c", "*.h", "*.cpp", "*.hpp", "*.py")
HUNK = re.compile(r"^@@ -\d+(?:,\d+)? \+(\d+)")


def added_lines(base: str) -> dict[str, list[tuple[int, bool, str]]]:
    """For each changed file, its hunks' lines after the change: line number, whether it was added, and text."""
    diff = subprocess.run(
        ["git", "-c", "core.quotePath=false", "diff", "-U1", "--no-ext-diff", "--dst-prefix=b/", f"{base}...HEAD", "--"]
        + list(SOURCES),
        check=True,
        capture_output=True,
        encoding="utf-8",
        errors="replace",
    ).stdout
    files: dict[str, list[tuple[int, bool, str]]] = {}
    name, number = None, 0
    for line in diff.split("\n"):
        if line.startswith("diff --git "):
            name, number = None, 0
        elif not number and line.startswith('+++ "'):
            raise SystemExit(f"Rename this file, its name has a character git has to escape: {line[4:]}")
        elif not number and line.startswith("+++ b/"):
            name = line[len("+++ b/") :].rstrip("\t")
        elif hunk := HUNK.match(line):
            number = int(hunk[1])
        elif name and number and line[:1] in ("+", " "):
            files.setdefault(name, []).append((number, line[0] == "+", line[1:]))
            number += 1
    return files


def main() -> None:
    files = added_lines(sys.argv[1])
    with tempfile.TemporaryDirectory() as folder:
        for name, lines in files.items():
            path = Path(folder, name)
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("".join(f"{text}\n" for _, _, text in lines), encoding="utf-8")
        if not files:
            print("No source files changed.")
            return
        scan = subprocess.run(["aislop", "scan", "--json"], cwd=folder, capture_output=True, encoding="utf-8")
        try:
            findings = json.loads(scan.stdout)["diagnostics"]
        except (ValueError, KeyError):
            raise SystemExit(f"aislop didn't run:\n{scan.stdout}\n{scan.stderr}") from None
    failed = False
    for finding in findings:
        # Other rules see broken code, because these are only pieces of files, and can name a line past the end.
        if finding["rule"] not in RULES:
            continue
        number, added, text = files[finding["filePath"]][max(finding["line"], 1) - 1]
        if added:
            failed = True
            print(f"{finding['filePath']}:{number}: {finding['message']}\n    {text.strip()}")
    if failed:
        raise SystemExit("Rewrite or remove these comments. docs/WRITING.md says what a comment is for.")
    print("No problems in the new comments.")


if __name__ == "__main__":
    main()
