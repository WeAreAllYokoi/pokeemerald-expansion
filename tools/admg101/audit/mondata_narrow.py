#!/usr/bin/env python3
"""Narrowings (clang all.log) of a content value read through the GetMonData family: MON_DATA_SPECIES, HELD_ITEM,
MOVE1-4, HIDDEN_NATURE, TERA_TYPE, MET_LOCATION, POKEBALL.   mondata_narrow.py <all.log>"""

import re
import sys

log = open(sys.argv[1], errors="replace").read().splitlines()
warn = re.compile(
    r"^(\S+?):(\d+):(\d+): warning: implicit conversion loses integer precision: '([^']+)'.* to '([^']+)'"
)
code = re.compile(r"^\s*(\d+) \| (.*)$")
field = re.compile(
    r"^(Get\w*MonData\w*|GetBoxOrPartyMonData|GetCurrentBoxMonData)\s*\((?:[^()]|\([^()]*\))*?MON_DATA_(SPECIES|SPECIES_OR_EGG|HELD_ITEM|MOVE[1-4]|HIDDEN_NATURE|TERA_TYPE|MET_LOCATION|POKEBALL)\b"
)
out = set()
for i, line in enumerate(log):
    m = warn.match(line)
    if not m:
        continue
    for j in range(i + 1, min(i + 3, len(log))):
        c = code.match(log[j])
        if c:
            expr = c.group(2)[int(m.group(3)) - 1 :]
            expr = re.sub(r"^(\(\s*[\w ]+\s*\*?\s*\)\s*|\(\s*)+", "", expr)
            if field.match(expr):
                out.add(f"{m.group(1)}:{m.group(2)}: {m.group(4)} -> {m.group(5)}: {c.group(2).strip()[:160]}")
            break
print("\n".join(sorted(out)))
