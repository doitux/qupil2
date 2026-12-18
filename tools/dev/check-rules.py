#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Qupil contributors
# SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
"""Fast static checks of fixed project rules (CTest "rules", a few seconds).

    python3 -I tools/dev/check-rules.py                      # the rules; exit 1 on a violation
    python3 -I tools/dev/check-rules.py --base origin/main   # also: warn when a data path changed
                                                             # without a changed test using it
    python3 -I tools/dev/check-rules.py --base REF --strict  # … and fail instead of warning
    python3 -I tools/dev/test_check_rules.py                 # the checker's own counter-tests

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


def changed_files(base):
    out = subprocess.run(["git", "diff", "--name-only", f"{base}...HEAD"], cwd=ROOT,
                         capture_output=True, text=True, check=True).stdout.split()
    return out


# The data core and the app's data paths (tasks, notes, archive, documents)
DATA_PATHS = ("src/core/", "src/app/Practice", "src/app/DataService", "src/app/NoteFormat",
              "src/app/ArchiveFormat", "src/app/DocumentService", "src/app/BookletService")


def class_of(path):
    """The class a data file belongs to: the most frequent 'Name::' qualifier, else its stem."""
    try:
        text = path.read_text(encoding="utf-8")
    except OSError:
        return path.stem
    counts = {}
    for name in re.findall(r"\b([A-Z]\w+)::", text):
        counts[name] = counts.get(name, 0) + 1
    for name in list(counts):
        if re.fullmatch(r"Q[A-Z]\w*|Qt|std", name):
            del counts[name]   # Qt's classes, not the file's own
    return max(counts, key=counts.get) if counts else path.stem


def warn_core_without_tests(base, strict=False):
    """A change to a data path comes with a test that uses that class (Arbeitsweise, Regel 2).
    A warning; with --strict an error."""
    try:
        out = changed_files(base)
    except (OSError, subprocess.CalledProcessError) as e:
        print(f"note: could not compare with {base}: {e}")
        return
    tests = [ROOT / f for f in out if f.startswith("tests/") or f.startswith("src/app/UiTest")]
    test_text = ""
    for t in tests:
        if t.exists():
            test_text += t.read_text(encoding="utf-8", errors="replace")
    untested = []
    for f in out:
        if not f.startswith(DATA_PATHS) or not (ROOT / f).exists():
            continue
        name = class_of(ROOT / f)
        if not re.search(rf"\b{re.escape(name)}\b", test_text):
            untested.append(f"{f} ({name})")
    if untested:
        msg = "data paths changed without a changed test that uses them: " + ", ".join(untested)
        if strict:
            fail("Datenweg ohne Test", "diff", msg)
        else:
            print(f"::warning title=Data path without test::{msg}")
            print("warning:", msg)


KNOWLEDGE = ROOT / ".qupil-wissen"
GUIDELINES = "themen/qupil2-entwicklungsleitlinien.md"
OPEN_POINTS = "themen/qupil2-offene-punkte.md"
OPEN_POINT = re.compile(r"^- (OP-\d{2,}) \| Ziel: Phase (\d+) \| Stand: (offen|erledigt|verschoben) \| \S")
LOOKS_LIKE_POINT = re.compile(r"^\s*[-–—*•]?\s*OP-\d")
REPORT_POINT = re.compile(r"^- (OP-\d{2,}) \| Stand: (erledigt|verschoben) \| (Nachweis|Grund): (.{10,})$")
REPORT_NAME = re.compile(r"^\d{4}-\d{2}-\d{2}-phase-(\d+)-[a-z0-9-]+\.md$")
# Reports from this day on follow Leitlinien §4.7 as of 18.12.2026 (whole code, rule check)
REPORT_RULES_SINCE = "2026-12-18"


def prose_lines(text):
    """The lines of a report outside code blocks and quotes."""
    out = []
    fenced = False
    for line in text.splitlines():
        if line.lstrip().startswith("```"):
            fenced = not fenced
            continue
        if not fenced and not line.lstrip().startswith(">"):
            out.append(line)
    return out


def section(lines, heading):
    """The lines under a '## heading' up to the next '## ' heading, or None."""
    for i, line in enumerate(lines):
        if line.strip() == heading:
            body = []
            for rest in lines[i + 1:]:
                if rest.startswith("## "):
                    break
                body.append(rest)
            return body
    return None


_known_commits = {}


def full_history():
    """Commits can be checked (not a shallow clone, git present). The CI job "Project rules" has
    the full history; the CTest run inside a shallow build checkout skips commit evidence."""
    if "full" not in _known_commits:
        r = subprocess.run(["git", "rev-parse", "--is-shallow-repository"], cwd=ROOT, capture_output=True, text=True)
        _known_commits["full"] = r.returncode == 0 and r.stdout.strip() == "false"
        if not _known_commits["full"]:
            print("note: shallow clone or no git – commits named as evidence are not checked here")
    return _known_commits["full"]


def commit_exists(sha):
    if not full_history():
        return True
    if sha not in _known_commits:
        r = subprocess.run(["git", "cat-file", "-e", f"{sha}^{{commit}}"], cwd=ROOT, capture_output=True)
        _known_commits[sha] = r.returncode == 0
    return _known_commits[sha]


_test_text = None


def test_sources():
    global _test_text
    if _test_text is None:
        parts = [p.read_text(encoding="utf-8", errors="replace") for p in sorted((ROOT / "tests").glob("*.cpp"))]
        parts += [p.read_text(encoding="utf-8", errors="replace") for p in sorted((ROOT / "src/app").glob("UiTest*.cpp"))]
        _test_text = "\n".join(parts)
    return _test_text


def check_evidence(where, text):
    """Test names and commits named in `backticks` must exist (no evidence made up)."""
    for token in re.findall(r"`([^`]+)`", text):
        token = token.strip()
        if re.fullmatch(r"[0-9a-f]{7,40}", token):
            if not commit_exists(token):
                fail("Beleg", where, f"commit {token} does not exist")
        elif re.fullmatch(r"[a-z][a-zA-Z0-9]+(\(\))?", token) and re.search(r"[A-Z]", token):
            name = token.rstrip("()")
            if not re.search(rf"\b{re.escape(name)}\b", test_sources()):
                fail("Beleg", where, f"test {name} not found in tests/ or the UI tests")


def guideline_keys():
    path = KNOWLEDGE / GUIDELINES
    text = path.read_text(encoding="utf-8") if path.exists() else ""
    m = re.search(r"<!-- abgleich-start -->(.*?)<!-- abgleich-end -->", text, re.S)
    if not m:
        fail("Leitlinien", GUIDELINES, "no list of Abgleich keys (<!-- abgleich-start --> … <!-- abgleich-end -->)")
        return []
    return re.findall(r"^- `(A-[^`]+)`", m.group(1), re.M)


def open_points():
    """{OP: (phase, state)} from the list; malformed lines are errors."""
    path = KNOWLEDGE / OPEN_POINTS
    if not path.exists():
        fail("offene-punkte", OPEN_POINTS, "missing")
        return {}
    seen = {}
    for n, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        if not LOOKS_LIKE_POINT.match(line):
            continue
        m = OPEN_POINT.match(line)
        if not m:
            fail("offene-punkte", f"{path.name}:{n}", "line does not follow '- OP-NN | Ziel: Phase N | Stand: … | …'")
            continue
        if m.group(1) in seen:
            fail("offene-punkte", f"{path.name}:{n}", f"{m.group(1)} used twice")
        seen[m.group(1)] = (int(m.group(2)), m.group(3))
    return seen


def phase_reports():
    """{phase: [report paths, oldest first]}"""
    out = {}
    for report in sorted((KNOWLEDGE / "pruefberichte").glob("*.md")):
        m = re.search(r"-phase-(\d+)-", report.name)
        if m:
            out.setdefault(int(m.group(1)), []).append(report)
    return out


def check_open_points():
    """Leitlinien §4.7 (user's request 18.12.2026): every point deferred to a phase stands with its
    state and evidence in that phase's newest report, so none is overlooked."""
    points = open_points()
    reports = phase_reports()
    for point, (phase, state) in sorted(points.items()):
        if state == "erledigt" and phase not in reports:
            fail("offene-punkte", OPEN_POINTS, f"{point} is done, but phase {phase} has no report")
    for phase, files in sorted(reports.items()):
        newest = files[-1]
        if newest.name[:10] < REPORT_RULES_SINCE:
            continue   # reports before the rule
        mine = {p: s for p, (ph, s) in points.items() if ph == phase}
        body = section(prose_lines(newest.read_text(encoding="utf-8")), "## Offene Punkte")
        if body is None:
            if mine:
                fail("offene-punkte", newest.name, "no section '## Offene Punkte'")
            continue
        named = {}
        for line in body:
            if not LOOKS_LIKE_POINT.match(line):
                continue
            m = REPORT_POINT.match(line)
            if not m:
                fail("offene-punkte", newest.name,
                     f"'{line.strip()[:60]}' – needs '- OP-NN | Stand: erledigt | Nachweis: …' "
                     "or '- OP-NN | Stand: verschoben | Grund: …'")
                continue
            point, state, kind, rest = m.groups()
            named[point] = state
            if (state == "erledigt") != (kind == "Nachweis"):
                fail("offene-punkte", newest.name, f"{point}: erledigt needs 'Nachweis', verschoben needs 'Grund'")
            if state == "verschoben" and "Nutzer" not in rest:
                fail("offene-punkte", newest.name, f"{point}: postponing is the user's decision – name it")
            if state == "erledigt" and "`" not in rest:
                fail("offene-punkte", newest.name, f"{point}: name the test (in `backticks`)")
            check_evidence(f"{newest.name} {point}", rest)
        for point, state in sorted(mine.items()):
            if point not in named:
                fail("offene-punkte", newest.name, f"{point} (target phase {phase}) is not named in '## Offene Punkte'")
            elif state != named[point]:
                fail("offene-punkte", newest.name, f"{point}: '{named[point]}' here, '{state}' in the list")


def check_reports():
    """Leitlinien §4.7: a report invites the whole new code in depth and holds the check against
    the guidelines with evidence, one row per key (reports from 18.12.2026 on)."""
    keys = guideline_keys()
    for report in sorted((KNOWLEDGE / "pruefberichte").glob("*.md")):
        if report.name[:10] < REPORT_RULES_SINCE:
            continue
        lines = prose_lines(report.read_text(encoding="utf-8"))
        if not REPORT_NAME.match(report.name) and not any(l.strip() == "Phase: keine" for l in lines):
            fail("pruefbericht", report.name, "name it JJJJ-MM-TT-phase-N-thema.md, or say 'Phase: keine'")
        if not any("ganzen neuen Code" in l for l in lines):
            fail("pruefbericht", report.name, "no request to review the whole new code in depth (§4.7)")
        body = section(lines, "## Abgleich mit den Leitlinien")
        if body is None:
            fail("pruefbericht", report.name, "no section '## Abgleich mit den Leitlinien' (§4.7)")
            continue
        rows = {}
        for line in body:
            cells = [c.strip() for c in line.strip().strip("|").split("|")] if line.strip().startswith("|") else []
            if cells and re.fullmatch(r"`?(A-[^`|]+)`?", cells[0]):
                rows[cells[0].strip("`")] = cells
        for key in keys:
            cells = rows.get(key)
            if not cells:
                fail("pruefbericht", report.name, f"Abgleich: no row for {key}")
                continue
            evidence = cells[-1]
            if len(cells) < 3 or evidence in ("", "-", "–") or (len(evidence) < 10 and not evidence.startswith("nicht anwendbar")):
                fail("pruefbericht", report.name, f"Abgleich {key}: no evidence")
            elif evidence.startswith("nicht anwendbar") and len(evidence) < 25:
                fail("pruefbericht", report.name, f"Abgleich {key}: 'nicht anwendbar' needs a reason")
            check_evidence(f"{report.name} {key}", " | ".join(cells[1:]))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--base", help="also warn when a data path changed since BASE without a test using it")
    ap.add_argument("--strict", action="store_true", help="with --base: a data path without test is an error")
    args = ap.parse_args()
    check_text_touch()
    check_release_limits()
    check_open_points()
    check_reports()
    if args.base:
        warn_core_without_tests(args.base, args.strict)
    for p in problems:
        print(p)
    print(f"rules: {'FAILED' if problems else 'ok'} ({len(problems)} problem(s))")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
