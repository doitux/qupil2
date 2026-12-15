#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Qupil contributors
# SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
"""Fast static checks of fixed project rules (CTest "rules", a few seconds).

    python3 -I tools/dev/check-rules.py               # the rules; exit 1 on a violation
    python3 -I tools/dev/check-rules.py --base REF    # also: warn when src/core changed without tests

The rules come from .qupil-wissen/themen/qupil2-entwicklungsleitlinien.md, section
"Arbeitsweise bei jeder Änderung". A rule changes only together with that file.
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

# Release limits (Leitlinien §5.3): change these only with an explicit release.
PRODUCTIVE_SCHEMA = 8
SYNC_FORMAT = 2

# Text inputs that may stay without TextTouch, each with its reason.
TEXT_INPUT_EXCEPTIONS = {
    "qml/components/InputField.qml": "the shared field itself; TextTouch is inside",
    "qml/components/TextTouch.qml": "usage example in a comment",
    "qml/components/LineScroll.qml": "usage example in a comment",
    "qml/components/TimeField.qml": "time with input mask 99:99, no text selection",
}
TEXT_INPUT = re.compile(r"^\s*(TextField|TextArea|TextEdit)\s*\{")

problems = []


def fail(rule, where, text):
    problems.append(f"[{rule}] {where}: {text}")


def block_end(lines, start):
    """Index of the line that closes the block opened on lines[start]."""
    depth = 0
    for i in range(start, len(lines)):
        code = lines[i].split("//", 1)[0]
        depth += code.count("{") - code.count("}")
        if depth <= 0 and i > start or (i == start and depth == 0):
            return i
    return len(lines) - 1


def check_text_touch():
    """Every text input of the teacher app selects text by finger (TextTouch or InputField)."""
    for path in sorted((ROOT / "qml").rglob("*.qml")):
        rel = path.relative_to(ROOT).as_posix()
        if rel in TEXT_INPUT_EXCEPTIONS:
            continue
        lines = path.read_text(encoding="utf-8").splitlines()
        for i, line in enumerate(lines):
            if line.lstrip().startswith("//") or not TEXT_INPUT.match(line):
                continue
            end = block_end(lines, i)
            if not any("TextTouch" in l for l in lines[i:end + 1]):
                fail("TextTouch", f"{rel}:{i + 1}",
                     "text input without TextTouch – use InputField or add TextTouch "
                     "(qupil2-textauswahl-touch.md)")


def check_release_limits():
    schema_h = (ROOT / "src/core/Schema.h").read_text(encoding="utf-8")
    m = re.search(r"constexpr int Version = (\d+);", schema_h)
    if not m or int(m.group(1)) != PRODUCTIVE_SCHEMA:
        fail("Freigabegrenze", "src/core/Schema.h",
             f"productive Schema::Version must stay {PRODUCTIVE_SCHEMA} until it is released explicitly")
    sync_h = (ROOT / "src/core/FolderSync.h").read_text(encoding="utf-8")
    m = re.search(r"constexpr int Version = (\d+);", sync_h)
    if not m or int(m.group(1)) != SYNC_FORMAT:
        fail("Freigabegrenze", "src/core/FolderSync.h",
             f"SyncFormat::Version must stay {SYNC_FORMAT}: a new format locks older devices out")


def warn_core_without_tests(base):
    """A change to the data core comes with a test (Arbeitsweise, Regel 2). Warning only."""
    try:
        out = subprocess.run(["git", "diff", "--name-only", f"{base}...HEAD"], cwd=ROOT,
                             capture_output=True, text=True, check=True).stdout.split()
    except (OSError, subprocess.CalledProcessError) as e:
        print(f"note: could not compare with {base}: {e}")
        return
    core = [f for f in out if f.startswith("src/core/")]
    tests = [f for f in out if f.startswith("tests/")]
    if core and not tests:
        msg = "src/core changed without a change in tests/: " + ", ".join(core)
        print(f"::warning title=Data core without test::{msg}")
        print("warning:", msg)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--base", help="also warn when src/core changed since BASE without tests")
    args = ap.parse_args()
    check_text_touch()
    check_release_limits()
    if args.base:
        warn_core_without_tests(args.base)
    for p in problems:
        print(p)
    print(f"rules: {'FAILED' if problems else 'ok'} ({len(problems)} problem(s))")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
