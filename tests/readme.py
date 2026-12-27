#!/usr/bin/env python3
"""README.md quotes the source. This makes sure that it still does.

A quote has the file's name in a comment on the line before it:

    <!-- src/main.c -->
    ```c
    ...

Each quote must be in that file, line for line. A line of only "// ..." or
"# ..." stands for lines left out. The links to files are checked, too.
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
readme = (ROOT / "README.md").read_text()
errors = []

quotes = re.findall(r"^<!-- (\S+) -->\n```\w*\n(.*?)^```$", readme, re.M | re.S)
for name, quote in quotes:
    source = (ROOT / name).read_text()
    at = 0
    for part in re.split(r"^ *(?://|#) \.\.\.\n", quote, flags=re.M):
        found = source.find(part.strip("\n"), at)
        if found < 0:
            errors.append(f"not in {name} (any more):\n{part}")
            break
        at = found + len(part.strip("\n"))

unmarked = len(re.findall(r"^```(?:c|cmake|python)$", readme, re.M)) - len(quotes)
if unmarked:
    errors.append(f"{unmarked} pieces of code without the name of their file")
for link in re.findall(r"\]\(([^)#:]+)(?:#[^)]*)?\)", readme):
    if not (ROOT / link).exists():
        errors.append(f"a link to {link}, which doesn't exist")
anchors = {re.sub(r"[^\w\- ]", "", h.lower()).replace(" ", "-") for h in re.findall(r"^#+ (.*)$", readme, re.M)}
for link in re.findall(r"\]\(#([^)]+)\)", readme):
    if link not in anchors:
        errors.append(f"a link to #{link}, which isn't a heading")

print(f"{len(quotes)} quotes")
if errors:
    sys.exit("\n".join(errors))
