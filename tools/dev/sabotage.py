#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Qupil contributors
# SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
"""Sabotage check (Leitlinien §4.6.2): turn each repair back alone and see its test fail – at the
step that guards it.

    python3 -I tools/dev/sabotage.py CASES.json [--only NAME …] [--out RESULT.txt]
    python3 -I tools/dev/test_sabotage.py      # the tool's own counter-tests

CASES.json is a list of cases:

    { "name": "…", "edits": [ { "file": "src/…", "find": "…", "replace": "…" } ],
      "unit": { "binary": "tst_practice_history", "test": "endedLessonIsReadOnly", "expect": "…" } }
    { "name": "…", "edits": [ … ],
      "ui": { "case": "practice-lesson-flow", "size": "390x844", "step": "before the start is refused" } }
    { "name": "…", "edits": [ { "file": "student/…", … } ],
      "unit": { "app": "student", "binary": "tst_studentapp", "test": "…", "expect": "…" } }   (the student app's tests)

The repository must be clean: the tool copies HEAD into $QUPIL_WORK/qt68 (tools/dev/local-build.sh)
and names that commit in its result. Each case changes the copy (never the repository), builds,
runs the named test and restores the file.

"caught" means: the unit test failed with the failure named by "expect" (a part of the FAIL! line or of
its Actual/Expected lines; without "expect" the case is not counted), or the UI
case failed at the step named by "step" (a part of the step's text in results.md). A UI case
failing at another step is "WRONG STEP" – an unrelated failure proves nothing (review round 4). A
pattern not found exactly once is reported, not guessed. A failing restore build fails the run.
The result file is the tool's own output, nothing written by hand.
"""
import argparse
import json
import os
import re
import subprocess
import sys
from datetime import datetime
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
WORK = Path(os.environ.get("QUPIL_WORK", "/home/claude/work"))
TREE = WORK / "qt68" / "src-tree"
BUILD = WORK / "qt68" / "build"
STUDENT_BUILD = WORK / "qt68" / "student-build"
QT68 = str(HERE / "qt68.sh")   # where Qt 6.8 is
RECORD = False


def build(target=None, folder=None):
    cmd = [QT68, "cmake", "--build", ".", "-j2"] + (["--target", target] if target else [])
    return subprocess.run(cmd, cwd=folder or BUILD, capture_output=True, text=True)


def student_folder():
    """The student app's build of the copy, set up on first use (it has a build of its own)."""
    if not (STUDENT_BUILD / "build.ninja").exists():
        subprocess.run([QT68, "cmake", "-S", str(TREE / "student"), "-B", str(STUDENT_BUILD), "-G", "Ninja"],
                       capture_output=True, text=True, check=True)
    return STUDENT_BUILD


def failures(output):
    """The failures of a Qt test's output: each FAIL! line with its indented lines (Actual,
    Expected, Loc), as one text."""
    blocks = []
    for line in output.splitlines():
        if line.startswith("FAIL!"):
            blocks.append(line.strip())
        elif blocks and line.startswith((" ", "\t")) and not line.strip().startswith("Loc:"):
            blocks[-1] += " " + line.strip()
    return blocks


def unit_result(output, expect=""):
    """'caught …', 'WRONG FAILURE …' or 'NOT CAUGHT' from a Qt test's output. \a expect: a part of
    the failure the mutation must cause (the assertion that guards the repair, review round 5)."""
    fails = failures(output)
    if not fails:
        return "NOT CAUGHT"
    if not expect:
        return "NO EXPECT NAMED: " + fails[0][:160]
    if not any(expect in f for f in fails):
        return "WRONG FAILURE: " + fails[0][:160]
    return "caught: " + re.sub(r"^FAIL!\s*:\s*\S+\s*", "", next(f for f in fails if expect in f))[:160]


def ui_result(results_md, case, step):
    """'caught at …', 'WRONG STEP …' or 'NOT CAUGHT' from results.md of a UI run: the case must
    have failed at the step whose text contains \\a step."""
    for line in results_md.splitlines():
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if len(cells) < 4 or not cells[1].startswith(case + " "):
            continue
        if cells[0] != "❌":
            return "NOT CAUGHT"
        failure = cells[3]
        if not step:
            return "NO STEP NAMED: " + failure[:160]
        return ("caught at " if step in failure else "WRONG STEP: ") + failure[:160]
    return "NOT CAUGHT (case not run)"


def run_case(case):
    originals = {}
    try:
        for edit in case["edits"]:
            path = TREE / edit["file"]
            originals.setdefault(path, path.read_text(encoding="utf-8"))
            current = path.read_text(encoding="utf-8")
            if current.count(edit["find"]) != 1:
                return f"PATTERN FOUND {current.count(edit['find'])} TIMES in {edit['file']}"
            path.write_text(current.replace(edit["find"], edit["replace"]), encoding="utf-8")
        if "unit" in case:
            folder = student_folder() if case["unit"].get("app") == "student" else BUILD
            if build(case["unit"]["binary"], folder).returncode:
                return "BUILD FAILED"
            env = dict(os.environ, QT_QPA_PLATFORM="offscreen")
            r = subprocess.run([QT68, f"./{case['unit']['binary']}", case["unit"]["test"]], cwd=folder, env=env,
                               capture_output=True, text=True)
            if RECORD:
                return "RECORD: " + " || ".join(failures(r.stdout))
            return unit_result(r.stdout, case["unit"].get("expect", ""))
        if build("qupil").returncode:   # the app only: the UI test runs in it
            return "BUILD FAILED"
        ui = case["ui"]
        subprocess.run([str(HERE / "local-test.sh"), "--no-build", ui["case"], ui.get("size", "390x844"), "sabotage"],
                       capture_output=True, text=True)
        results = WORK / "tr" / "sabotage" / "s" / "results.md"
        return ui_result(results.read_text(encoding="utf-8") if results.exists() else "", ui["case"], ui.get("step", ""))
    finally:
        for path, text in originals.items():
            path.write_text(text, encoding="utf-8")


def git(*args):
    return subprocess.run(["git", *args], cwd=REPO, capture_output=True, text=True).stdout.strip()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("cases")
    ap.add_argument("--only", nargs="*", default=[])
    ap.add_argument("--out")
    ap.add_argument("--kind", choices=["unit", "ui"], help="only the data (unit) or the UI cases")
    ap.add_argument("--record", action="store_true",
                    help="print each unit case's whole failure, to choose its 'expect' (no result file)")
    args = ap.parse_args()
    # The commit the result is about: a clean repository, copied and built as it is
    if args.record:
        args.out = None
    elif git("status", "--porcelain"):
        print("the repository has uncommitted changes: commit first, the result names one commit")
        return 2
    global RECORD
    RECORD = args.record
    # One at a time: another build would put the repair back into the copy, or take its sabotage for the code
    if not os.environ.get("QUPIL_LOCKED"):
        import fcntl   # here: Windows has none, and its CI runs only the counter-tests
        (WORK / "qt68").mkdir(parents=True, exist_ok=True)
        lock = open(WORK / "qt68" / "lock", "w")   # held until the program ends
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError:
            print("another build or test run is going on")
            return 2
        os.environ["QUPIL_LOCKED"] = "1"
    commit = git("rev-parse", "--short=8", "HEAD")
    if subprocess.run([str(HERE / "local-build.sh")], capture_output=True, text=True).returncode:
        print(f"the build of {commit} fails: no sabotage check on a broken build")
        return 2
    cases = json.loads(Path(args.cases).read_text(encoding="utf-8"))
    qt = subprocess.run([QT68, "qmake6", "-query", "QT_VERSION"], capture_output=True, text=True).stdout.strip() or "?"
    lines = [f"Sabotage check {datetime.now():%Y-%m-%d %H:%M}, commit {commit}, cases {args.cases}, local Qt {qt}"]
    bad = 0
    count = 0
    for case in cases:
        if args.only and case["name"] not in args.only:
            continue
        if args.kind and (args.kind == "unit") != ("unit" in case):
            continue
        count += 1
        result = run_case(case)
        where = case["unit"]["test"] if "unit" in case else "UI " + case["ui"]["case"]
        ok = result.startswith("caught")
        line = f"{'caught' if ok else result.split(':')[0]:12} {case['name']}  ({where}) – {result}"
        print(line, flush=True)
        lines.append(line)
        bad += not ok
    restored = build()
    if restored.returncode == 0 and any(c.get("unit", {}).get("app") == "student" for c in cases):
        restored = build(folder=student_folder())
    lines.append(f"{count - bad} of {count} caught; build restored: {'ok' if restored.returncode == 0 else 'FAILED'}")
    print(lines[-1])
    if args.out:
        Path(args.out).write_text("\n".join(lines) + "\n", encoding="utf-8")
    return 1 if bad or restored.returncode else 0


if __name__ == "__main__":
    sys.exit(main())
