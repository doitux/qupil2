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
                     "(qupil2-editor-touch-plan.md)")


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
    # The data core and the app's data paths (tasks, notes, archive, documents)
    data_paths = ("src/core/", "src/app/Practice", "src/app/DataService", "src/app/NoteFormat",
                  "src/app/ArchiveFormat", "src/app/DocumentService", "src/app/BookletService")
    core = [f for f in out if f.startswith(data_paths)]
    tests = [f for f in out if f.startswith("tests/")]
    if core and not tests:
        msg = "data paths changed without a change in tests/: " + ", ".join(core)
        print(f"::warning title=Data core without test::{msg}")
        print("warning:", msg)


KNOWLEDGE = ROOT / ".qupil-wissen"
OPEN_POINT = re.compile(r"^- (OP-\d+) \| Ziel: Phase (\d+) \| Stand: (offen|erledigt|verschoben) \| \S")
# Reports from this day on follow Leitlinien §4.7 as of 18.12.2026 (whole code, rule check)
REPORT_RULES_SINCE = "2026-12-18"


def check_open_points():
    """Leitlinien §4.7 (user's request 18.12.2026): every point deferred to a phase is named by
    its number in that phase's report, so none is overlooked."""
    path = KNOWLEDGE / "themen" / "qupil2-offene-punkte.md"
    if not path.exists():
        fail("offene-punkte", str(path), "missing")
        return
    seen = {}
    for n, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        if not line.startswith("- OP-"):
            continue
        m = OPEN_POINT.match(line)
        if not m:
            fail("offene-punkte", f"{path.name}:{n}", "line does not follow '- OP-NN | Ziel: Phase N | Stand: … | …'")
            continue
        if m.group(1) in seen:
            fail("offene-punkte", f"{path.name}:{n}", f"{m.group(1)} used twice")
        seen[m.group(1)] = int(m.group(2))
    reports = sorted((KNOWLEDGE / "pruefberichte").glob("*.md"))
    for point, phase in sorted(seen.items()):
        for report in reports:
            if re.search(rf"-phase-{phase}-", report.name) and point not in report.read_text(encoding="utf-8"):
                fail("offene-punkte", report.name, f"{point} (target phase {phase}) is not named in this report")


def check_reports():
    """Leitlinien §4.7: a report invites the whole new code in depth and holds the check against
    the guidelines (reports from 18.12.2026 on)."""
    for report in sorted((KNOWLEDGE / "pruefberichte").glob("*.md")):
        if report.name[:10] < REPORT_RULES_SINCE:
            continue
        text = report.read_text(encoding="utf-8")
        if "ganzen neuen Code" not in text:
            fail("pruefbericht", report.name, "no request to review the whole new code in depth (§4.7)")
        if "## Abgleich mit den Leitlinien" not in text:
            fail("pruefbericht", report.name, "no section '## Abgleich mit den Leitlinien' (§4.7)")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--base", help="also warn when src/core changed since BASE without tests")
    args = ap.parse_args()
    check_text_touch()
    check_release_limits()
    check_open_points()
    check_reports()
    if args.base:
        warn_core_without_tests(args.base)
    for p in problems:
        print(p)
    print(f"rules: {'FAILED' if problems else 'ok'} ({len(problems)} problem(s))")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
