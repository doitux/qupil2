#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Qupil contributors
# SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
"""Sabotage check (Leitlinien §4.6.2): turn each repair back alone and see its test fail.

    tools/dev/qt64build.sh                                    # once: the build tree
    python3 -I tools/dev/sabotage.py CASES.json [--only NAME …] [--out RESULT.txt]

CASES.json is a list of cases:

    { "name": "…", "edits": [ { "file": "src/…", "find": "…", "replace": "…" } ],
      "unit": { "binary": "tst_practice_history", "test": "endedLessonIsReadOnly" } }
    { "name": "…", "edits": [ … ], "ui": { "case": "practice-lesson-flow", "size": "390x844" } }

Each case changes the copy in $QUPIL_WORK/qt64test/src-tree (never the repository), builds,
runs the named test and restores the file. "caught" means the test failed with the change, as
it must. A pattern that is not found exactly once is reported, not guessed. The result goes to
the terminal and, with --out, to a file that the review report can name.
"""
import argparse
import json
import os
import subprocess
import sys
from datetime import datetime
from pathlib import Path

HERE = Path(__file__).resolve().parent
WORK = Path(os.environ.get("QUPIL_WORK", "/home/claude/work"))
TREE = WORK / "qt64test" / "src-tree"
BUILD = WORK / "qt64test" / "build"


def build(target=None):
    cmd = ["cmake", "--build", ".", "-j2"] + (["--target", target] if target else [])
    return subprocess.run(cmd, cwd=BUILD, capture_output=True, text=True)


def run_case(case):
    originals = {}
    try:
        for edit in case["edits"]:
            path = TREE / edit["file"]
            text = originals.get(path) or path.read_text(encoding="utf-8")
            originals.setdefault(path, text)
            current = path.read_text(encoding="utf-8")
            if current.count(edit["find"]) != 1:
                return f"PATTERN FOUND {current.count(edit['find'])} TIMES in {edit['file']}"
            path.write_text(current.replace(edit["find"], edit["replace"]), encoding="utf-8")
        if "unit" in case:
            r = build(case["unit"]["binary"])
            if r.returncode:
                return "BUILD FAILED"
            env = dict(os.environ, QT_QPA_PLATFORM="offscreen")
            r = subprocess.run([f"./{case['unit']['binary']}", case["unit"]["test"]], cwd=BUILD, env=env,
                               capture_output=True, text=True)
            return "caught" if "FAIL!" in r.stdout else "NOT CAUGHT"
        r = build()
        if r.returncode:
            return "BUILD FAILED"
        ui = case["ui"]
        r = subprocess.run([str(HERE / "local-test.sh"), "--no-build", ui["case"], ui.get("size", "390x844"), "sabotage"],
                           capture_output=True, text=True)
        if r.returncode != 0 and "FAILED" in r.stdout:
            step = next((l.split("FAILED", 1)[1].strip(" –") for l in r.stdout.splitlines() if "FAILED –" in l), "")
            return "caught" + (f" at {step}" if step else "")
        return "NOT CAUGHT"
    finally:
        for path, text in originals.items():
            path.write_text(text, encoding="utf-8")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("cases")
    ap.add_argument("--only", nargs="*", default=[])
    ap.add_argument("--out")
    args = ap.parse_args()
    if not TREE.exists() or not BUILD.exists():
        print("no build tree: run tools/dev/qt64build.sh first")
        return 2
    cases = json.loads(Path(args.cases).read_text(encoding="utf-8"))
    lines = [f"Sabotage check {datetime.now():%Y-%m-%d %H:%M}, {args.cases}"]
    bad = 0
    for case in cases:
        if args.only and case["name"] not in args.only:
            continue
        result = run_case(case)
        where = case["unit"]["test"] if "unit" in case else "UI " + case["ui"]["case"]
        line = f"{result if not result.startswith('caught at') else 'caught':12} {case['name']}  ({where})" + \
            (f" – {result[len('caught at '):]}" if result.startswith("caught at") else "")
        print(line, flush=True)
        lines.append(line)
        bad += not result.startswith("caught")
    restored = build()
    lines.append(f"{len(lines) - 1 - bad} of {len(lines) - 1} caught; build restored: {'ok' if restored.returncode == 0 else 'FAILED'}")
    print(lines[-1])
    if args.out:
        Path(args.out).write_text("\n".join(lines) + "\n", encoding="utf-8")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
