#!/usr/bin/env python3
"""Check docs/GUIDE.md against the source tree and the saved results.

It catches three kinds of stale documentation:
  - `path/file.c` that does not exist
  - `function()` that is not found in kernel/ or user/
  - "N checks" that differs from the saved waitpidtest logs
It cannot tell whether an explanation is right: reread those by hand.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
problems = []

source = "\n".join(
    f.read_text(errors="replace")
    for d in ("kernel", "user") for f in sorted((ROOT / d).iterdir())
    if f.suffix in (".c", ".h", ".S", ".pl"))

text = (ROOT / "docs/GUIDE.md").read_text(encoding="utf-8")
code = re.findall(r"`([^`\n]+)`", text)

for c in code:
    if re.fullmatch(r"[\w.-]+(/[\w.-]+)+", c) and not (ROOT / c).exists():
        problems.append("no such file: " + c)
    m = re.fullmatch(r"(\w+)\(.*\)", c)
    if m and not re.search(r"\b%s\b" % m.group(1), source):
        problems.append("no such function: " + c)

logs = sorted((ROOT / "results").glob("waitpidtest-*.log"))
if not logs:
    problems.append("no waitpidtest logs in results/")
for log in logs:
    m = re.search(r"WAITPIDTEST PASSED: (\d+) checks", log.read_text())
    if not m:
        problems.append("%s does not show a pass" % log.name)
        continue
    for n in re.findall(r"(\d+) checks", text):
        if n != m.group(1):
            problems.append("guide says %s checks, %s says %s" %
                            (n, log.name, m.group(1)))

for p in problems:
    print("PROBLEM:", p)
print("check-docs: %s" % ("%d problem(s)" % len(problems) if problems else "ok"))
sys.exit(1 if problems else 0)
