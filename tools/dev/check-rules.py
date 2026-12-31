#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Qupil contributors
# SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
"""Fast static checks of fixed project rules (CTest "rules", a few seconds).

    python3 -I tools/dev/check-rules.py                      # the rules; exit 1 on a violation
    python3 -I tools/dev/check-rules.py --base origin/main   # also: warn when a data path changed
                                                             # without a changed test using it
    python3 -I tools/dev/check-rules.py --base REF --strict  # … and fail instead of warning (CI); a commit
                                                             # line "No-test: Class – reason" allows one
    python3 -I tools/dev/check-rules.py --skip-commit-check  # CTest in a shallow checkout only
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
            # A TextTouch element, not the word in a comment or a string (review round 4)
            block = without_comments("\n".join(lines[i:end + 1]), strings=True)
            if not re.search(r"\bTextTouch\s*\{", block):
                fail("TextTouch", f"{rel}:{i + 1}",
                     "text input without TextTouch – use InputField or add TextTouch "
                     "(qupil2-editor-touch-plan.md)")


def release_version(path):
    """The value of the one 'constexpr int Version = N;' outside comments, else None (a commented
    line must not stand in for the real one, review round 4)"""
    found = re.findall(r"\bconstexpr\s+int\s+Version\s*=\s*(\d+)\s*;",
                       without_comments((ROOT / path).read_text(encoding="utf-8"), strings=True))
    return int(found[0]) if len(found) == 1 else None


def check_release_limits():
    if release_version("src/core/Schema.h") != PRODUCTIVE_SCHEMA:
        fail("Freigabegrenze", "src/core/Schema.h",
             f"productive Schema::Version must stay {PRODUCTIVE_SCHEMA} until it is released explicitly")
    if release_version("src/core/FolderSync.h") != SYNC_FORMAT:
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
        elif re.search(rf"^[ \t]+(?:struct|class|enum class) {name}\b", text, re.M):
            del counts[name]   # declared inside the file's class (23.12.2026)
    return max(counts, key=counts.get) if counts else path.stem


def warn_core_without_tests(base, strict=False):
    """A change to a data path comes with a test that uses that class (Arbeitsweise, Regel 2).
    A warning; with --strict an error."""
    try:
        out = changed_files(base)
    except (OSError, subprocess.CalledProcessError) as e:
        if strict:   # the gate must not drop out silently (review round 4)
            fail("Datenweg ohne Test", "diff", f"could not compare with {base}: {e}")
        else:
            print(f"note: could not compare with {base}: {e}")
        return
    tests = [ROOT / f for f in out if f.startswith("tests/") or f.startswith("src/app/UiTest")]
    test_text = ""
    for t in tests:
        if t.exists():
            test_text += t.read_text(encoding="utf-8", errors="replace")
    # A class named only in a comment (round 3) or a string (round 4) is no test
    test_text = without_comments(test_text, strings=True)
    # A data change without a test on purpose: a commit line "No-test: Class – reason"
    waived = {}
    try:
        log = subprocess.run(["git", "log", "--format=%B", f"{base}..HEAD"], cwd=ROOT, capture_output=True, text=True).stdout
        for m in re.finditer(r"^No-test: (\w+) [–-] (.{15,})$", log, re.M):
            waived[m.group(1)] = m.group(2)
    except OSError:
        pass
    untested = []
    for f in out:
        if not f.startswith(DATA_PATHS) or not (ROOT / f).exists():
            continue
        name = class_of(ROOT / f)
        if not re.search(rf"\b{re.escape(name)}\b", test_text) and name not in waived:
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
PRE_REVIEW_HEADING = "## Vorprüfung durch einen frischen Agenten"
PRE_REVIEW_REQUIRED = True


def prose_lines(text):
    """The lines of a report outside code blocks, quotes and HTML comments (a section hidden in
    <!-- … --> is not shown, so it counts for nothing, review round 4)."""
    text = re.sub(r"<!--.*?-->", "", text, flags=re.S)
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
SKIP_COMMIT_CHECK = False   # --skip-commit-check: only for the CTest run inside a shallow build checkout


def full_history():
    """Commits can be checked: git present and not a shallow clone."""
    if "full" not in _known_commits:
        r = subprocess.run(["git", "rev-parse", "--is-shallow-repository"], cwd=ROOT, capture_output=True, text=True)
        _known_commits["full"] = r.returncode == 0 and r.stdout.strip() == "false"
    return _known_commits["full"]


def commit_exists(sha):
    if sha not in _known_commits:
        r = subprocess.run(["git", "cat-file", "-e", f"{sha}^{{commit}}"], cwd=ROOT, capture_output=True)
        _known_commits[sha] = r.returncode == 0
    return _known_commits[sha]


def without_comments(text, strings=False):
    """C++/QML without // and /* */ comments (a name only in a comment proves nothing); with
    \a strings also without string literals. One pass, so '//' inside a string is no comment."""
    literal = r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|'
    def keep(m):
        t = m.group(0)
        if t.startswith(("//", "/*")) or strings:
            return " "
        return t
    return re.sub(literal + r"//[^\n]*|/\*.*?\*/", keep, text, flags=re.S)


_sources = {}


def sources(kind):
    """'tests': test files of both apps, 'ui': UI test files, 'code': app code (C++ and QML), all without comments."""
    if kind not in _sources:
        globs = {"tests": [("tests", "*.cpp"), ("student/tests", "*.cpp")], "ui": [("src/app", "UiTest*.cpp")],
                 "code": [("src", "**/*.cpp"), ("src", "**/*.h"), ("qml", "**/*.qml")]}[kind]
        parts = []
        for folder, pattern in globs:
            for path in sorted((ROOT / folder).glob(pattern)):
                # A test or code name only inside a string is none (review round 5); the UI cases
                # are named in strings (add(u"name"…)), so those keep theirs
                parts.append(without_comments(path.read_text(encoding="utf-8", errors="replace"), strings=kind != "ui"))
        _sources[kind] = "\n".join(parts)
    return _sources[kind]


def is_test(name):
    """A test function defined in tests/ or student/tests/ (not just named somewhere)."""
    return re.search(rf"\bvoid\s+{re.escape(name)}\s*\(", sources("tests")) is not None


def is_ui_case(name):
    """A UI test case: add(u"name"…) in the UI tests, or dialogs-<entry> of the keyboard test."""
    ui = sources("ui")
    if re.search(rf'add\(u"{re.escape(name)}"', ui):
        return True
    return name.startswith("dialogs-") and re.search(rf'u"{re.escape(name[len("dialogs-"):])}"_s', ui) is not None


def is_code_name(name):
    """A name defined in the app: Class::member, a function or property, or a QML type."""
    code = sources("code")
    if "::" in name:
        cls, member = name.split("::", 1)
        return re.search(rf"\b{re.escape(cls)}::{re.escape(member)}\b", code) is not None
    if any((ROOT / "qml").rglob(f"{name}.qml")):
        return True   # a QML type
    return re.search(rf"(\b{re.escape(name)}\s*\(|\bproperty\s+[\w<>]+\s+{re.escape(name)}\b|\bclass\s+{re.escape(name)}\b)",
                     code) is not None


def is_path(token):
    token = re.sub(r"[:#].*$", "", token)
    if (ROOT / token).exists():
        return True
    if "/" not in token and re.search(r"\.\w{1,4}$", token):
        return any(ROOT.glob(f"**/{token}"))
    return False


def check_token(where, token, require_strong=False):
    """One `reference`: what kind it is, or a problem. Returns its kind ('test', 'ui', 'commit',
    'code', 'path') or None. Every reference must be checkable (review round 3)."""
    token = token.strip().rstrip("()")
    if re.fullmatch(r"[0-9a-f]{7,40}", token):
        if not full_history() and SKIP_COMMIT_CHECK:
            return "commit"
        if not full_history():
            fail("Beleg", where, f"commit {token}: shallow clone or no git – run with the full history "
                                 "(or --skip-commit-check where that is intended)")
            return None
        if not commit_exists(token):
            fail("Beleg", where, f"commit {token} does not exist")
            return None
        return "commit"
    if re.fullmatch(r"[a-z][a-zA-Z0-9]*[A-Z][a-zA-Z0-9]*", token) and is_test(token):
        return "test"
    if re.fullmatch(r"[a-z0-9]+(-[a-z0-9]+)+", token) and is_ui_case(token):
        return "ui"
    if re.fullmatch(r"[A-Za-z_]\w*(::\w+)?", token) and len(token) >= 3 and is_code_name(token):
        return "code"
    if re.fullmatch(r"[\w.\-/]+(:\d+)?", token) and is_path(token):
        return "path"
    fail("Beleg", where, f"`{token}` is no test, UI case, commit, code name or file of this repository")
    return None


def check_evidence(where, text):
    """Every `reference` must exist (no evidence made up). Returns the kinds found."""
    return [k for k in (check_token(where, t) for t in re.findall(r"`([^`]+)`", text)) if k]


def guideline_keys():
    path = KNOWLEDGE / GUIDELINES
    text = path.read_text(encoding="utf-8") if path.exists() else ""
    m = re.search(r"<!-- abgleich-start -->(.*?)<!-- abgleich-end -->", text, re.S)
    if not m:
        fail("Leitlinien", GUIDELINES, "no list of Abgleich keys (<!-- abgleich-start --> … <!-- abgleich-end -->)")
        return []
    # "(Berichte ab JJJJ-MM-TT)": a rule that came later asks nothing of older reports
    return [(key, since) for key, since in
            re.findall(r"^- `(A-[^`]+)`(?:[^\n]*\(Berichte ab (\d{4}-\d\d-\d\d)\))?", m.group(1), re.M)]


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
    """{phase: [report paths under the current rules, oldest first]}: a report from before
    18.12.2026 does not count as a phase report (review round 3: an old one let points through)"""
    out = {}
    for report in sorted((KNOWLEDGE / "pruefberichte").glob("*.md")):
        m = REPORT_NAME.match(report.name)
        if m and report.name[:10] >= REPORT_RULES_SINCE:
            out.setdefault(int(m.group(1)), []).append(report)
    return out


def check_open_points():
    """Leitlinien §4.7 (user's request 18.12.2026): every point deferred to a phase stands with its
    state and evidence in that phase's newest report, so none is overlooked."""
    points = open_points()
    reports = phase_reports()
    # A point a report or a review request names must stand in the list, else the phase it was put
    # off to never sees it (review round 2 of phase 4: OP-90 stood in the report only)
    for folder in ("pruefberichte", "pruefauftraege"):
        for doc in sorted((KNOWLEDGE / folder).glob("*.md")):
            for point in sorted(set(re.findall(r"\bOP-\d{2,}\b", doc.read_text(encoding="utf-8"))) - set(points)):
                fail("offene-punkte", doc.name, f"{point} is named here, but not in {OPEN_POINTS}")
    for point, (phase, state) in sorted(points.items()):
        if state == "erledigt" and phase not in reports:
            fail("offene-punkte", OPEN_POINTS, f"{point} is done, but phase {phase} has no report")
    for phase, files in sorted(reports.items()):
        newest = files[-1]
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
            kinds = check_evidence(f"{newest.name} {point}", rest)
            if state == "erledigt" and not {"test", "ui"} & set(kinds) and "ohne eigenen Test" not in rest:
                fail("offene-punkte", newest.name, f"{point}: done needs a test or UI case of this repository in `backticks` "
                                                   "(or 'ohne eigenen Test' with the reason and a commit)")
            if state == "erledigt" and "ohne eigenen Test" in rest and "commit" not in kinds:
                fail("offene-punkte", newest.name, f"{point}: 'ohne eigenen Test' needs the commit in `backticks`")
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
        # Before the review request: a fresh agent that did not write the code checked it (user's
        # decision 18.12.2026, review round 5); its findings and what became of them
        pre = section(lines, PRE_REVIEW_HEADING)
        if PRE_REVIEW_REQUIRED and (pre is None or len(" ".join(pre).strip()) < 80):
            fail("pruefbericht", report.name, f"no section '{PRE_REVIEW_HEADING}' with its findings (§4.7)")
        elif PRE_REVIEW_REQUIRED and not re.search(r"\b(\d+ (Blocker|Befunde?)|keine Befunde)\b", " ".join(pre)):
            fail("pruefbericht", report.name, f"'{PRE_REVIEW_HEADING}': say how many findings (e.g. '3 Blocker', 'keine Befunde')")
        body = section(lines, "## Abgleich mit den Leitlinien")
        if body is None:
            fail("pruefbericht", report.name, "no section '## Abgleich mit den Leitlinien' (§4.7)")
            continue
        rows = {}
        for line in body:
            cells = [c.strip() for c in line.strip().strip("|").split("|")] if line.strip().startswith("|") else []
            if cells and re.fullmatch(r"`?(A-[^`|]+)`?", cells[0]):
                key = cells[0].strip("`")
                if key in rows:
                    fail("pruefbericht", report.name, f"Abgleich: {key} twice")
                rows[key] = cells
        for key, since in keys:
            if report.name[:10] < since:
                continue
            cells = rows.get(key)
            if not cells:
                fail("pruefbericht", report.name, f"Abgleich: no row for {key}")
                continue
            evidence = cells[-1]
            if len(cells) < 3 or evidence in ("", "-", "–") or (len(evidence) < 10 and not evidence.startswith("nicht anwendbar")):
                fail("pruefbericht", report.name, f"Abgleich {key}: no evidence")
            elif evidence.startswith("nicht anwendbar") and len(evidence) < 25:
                fail("pruefbericht", report.name, f"Abgleich {key}: 'nicht anwendbar' needs a reason")
            check_evidence(f"{report.name} {key}", " | ".join(cells[1:-1]))   # every reference exists
            # The evidence column itself names it (a reference in another column is no evidence, round 4)
            kinds = check_evidence(f"{report.name} {key}", evidence)
            if not kinds and not evidence.startswith("nicht anwendbar"):
                fail("pruefbericht", report.name, f"Abgleich {key}: name at least one test, UI case, commit or file "
                                                  "in `backticks` in the evidence column (prose alone proves nothing)")


WRITE_PATHS_DOC = "docs/tasks-model.md"
WRITE_PATHS_HEADING = "## Write paths and their guards (review round 4)"
GUARD_CELL = re.compile(r"^(yes\b.{3,}|(no|n/a) – .{5,})$")


def write_functions():
    """The functions that must stand in the table: every writing (non-const) function defined in
    DataServicePractice.cpp, and every public writing member of Practice."""
    names = []
    screen = without_comments((ROOT / "src/app/DataServicePractice.cpp").read_text(encoding="utf-8"), strings=True)
    for m in re.finditer(r"^[A-Za-z][\w:<>, ]*?\bDataService::(\w+)\(([^)]*)\)\s*(const)?\s*\{", screen, re.M | re.S):
        if not m.group(3) and m.group(1) not in names:
            names.append(m.group(1))
    header = without_comments((ROOT / "src/app/Practice.h").read_text(encoding="utf-8"), strings=True)
    public = header.split("public:", 1)[-1].split("private:", 1)[0]
    for m in re.finditer(r"^\s+(Q_INVOKABLE\s+)?(static\s+)?(explicit\s+)?[\w:<>]+\s+(\w+)\(([^;]*?)\)\s*(const)?\s*(override)?\s*;",
                         public, re.M | re.S):
        if not m.group(2) and not m.group(6) and m.group(4) != "Practice":
            names.append("Practice::" + m.group(4))
    return names


def check_write_paths():
    """Every write path of the tasks stands in the table with its guards and a test (review
    round 4: a write path without the guard for ended lessons came up only in a review)."""
    path = ROOT / WRITE_PATHS_DOC
    body = section(prose_lines(path.read_text(encoding="utf-8")), WRITE_PATHS_HEADING) if path.exists() else None
    if body is None:
        fail("Schreibwege", WRITE_PATHS_DOC, f"no section '{WRITE_PATHS_HEADING}'")
        return
    rows = {}
    for line in body:
        cells = [c.strip() for c in line.strip().strip("|").split("|")] if line.strip().startswith("|") else []
        m = re.fullmatch(r"`([\w:]+)`", cells[0]) if cells else None
        if not m:
            continue
        name = m.group(1)
        if name in rows:
            fail("Schreibwege", WRITE_PATHS_DOC, f"{name} twice")
        rows[name] = cells
        if len(cells) != 7:
            fail("Schreibwege", WRITE_PATHS_DOC, f"{name}: needs 7 columns (path, five guards, tests)")
            continue
        for guard, cell in zip(("Ended", "First day", "Foreign", "Loaded", "Private"), cells[1:6]):
            if not GUARD_CELL.match(cell):
                fail("Schreibwege", WRITE_PATHS_DOC, f"{name} / {guard}: 'yes …', 'no – reason' or 'n/a – reason'")
        kinds = check_evidence(f"{WRITE_PATHS_DOC} {name}", cells[6])
        if not {"test", "ui"} & set(kinds):
            fail("Schreibwege", WRITE_PATHS_DOC, f"{name}: name a test or UI case in `backticks`")
        if not is_code_name(name.split("::")[-1] if "::" not in name else name):
            fail("Schreibwege", WRITE_PATHS_DOC, f"{name}: no such function")
    for name in write_functions():
        if name not in rows:
            fail("Schreibwege", WRITE_PATHS_DOC, f"write path {name} has no row – say which guards hold for it")


# ---------------------------------------------------------------- reading and writing in one step (review round 14)
#
# The sync writes from its own connection. A save waits for it when it wants to write, so what was
# read before the wait can be old when it is written. Every function of the classes below that reads
# the data and then writes (itself or through another function) begins a Store::Transaction before
# the first of both. A new one without it fails here, not in a review.
# Not seen: another name for the store, QSqlQuery and meta() used directly, free functions, other
# classes, a second step after write.end(), a success returned without write.end() (rolled back).
# The step before phase 5 is to make that impossible instead (Leitlinien §4.8).

ONE_STEP_CLASSES = ("DataService", "DocumentService", "Practice")
ONE_STEP_NOT_NEEDED = {
    "DocumentService::archiveEntry": "only shows an entry; writes at most through archiveHtml",
    "DocumentService::archiveHtml": "Store::rewrite compares the content in its transaction",
    "DocumentService::convertLegacyArchives": "Store::rewrite compares the content in its transaction",
    "DocumentService::convertNext": "Store::rewrite compares the content in its transaction",
}
STEP_READ = re.compile(r"(?<![\w])(?:m_store|store)\s*->\s*(?:get|select|exists|writtenAt)\s*\(|(?<![\w])(?:m_data\s*->\s*)?(?:rows|scalar)\s*\(")
STEP_WRITE = re.compile(r"(?<![\w])(?:m_store|store)\s*->\s*(?:create|update|remove|retire|rewrite)\s*\(")
STEP_BEGIN = re.compile(r"\b(?:Qupil::)?Store::Transaction\s+\w+\s*\(\s*(?:m_store|store|m_data->m_store)\s*\)\s*;")
STEP_OLD_BEGIN = re.compile(r"->\s*beginBatch\s*\(")


def check_one_step():
    bodies = {}      # "Class::name" -> [(path, text of the body)], overloads together
    for path in sorted((ROOT / "src/app").glob("*.cpp")):
        text = without_comments(path.read_text(encoding="utf-8"))
        blank = re.sub(r'"(?:\\.|[^"\\\n])*"', lambda m: '"' + " " * (len(m.group(0)) - 2) + '"', text)
        for cls in ONE_STEP_CLASSES:
            for name, start, end in function_spans(blank, cls):
                bodies.setdefault(f"{cls}::{name}", []).append((path.relative_to(ROOT).as_posix(), blank[start:end]))
    names = {}
    for full in bodies:
        names.setdefault(full.split("::")[1], []).append(full)
    word = re.compile(r"(?<![\w:.>])(?:(?:m_data|m_practice|this|m_data->m_practice)\s*->\s*|(?:DataService|Practice)::)?(\w+)\s*\(")

    def calls(full, body):
        """(position, called function) – one of its own class first, else of the others"""
        for m in word.finditer(body):
            known = names.get(m.group(1))
            if known:
                own = full.split("::")[0] + "::" + m.group(1)
                yield m.start(), own if own in known and "->" not in m.group(0) else known[0] if own not in known or len(known) == 1 else own

    reads = {f for f, all_ in bodies.items() if any(STEP_READ.search(b) for _, b in all_)}
    writes = {f for f, all_ in bodies.items() if any(STEP_WRITE.search(b) for _, b in all_)}
    grown = True
    while grown:
        grown = False
        for full, all_ in bodies.items():
            for _, body in all_:
                for _, callee in calls(full, body):
                    for group in (reads, writes):
                        if callee in group and full not in group:
                            group.add(full)
                            grown = True
    for full, all_ in sorted(bodies.items()):
        for path, body in all_:
            if STEP_OLD_BEGIN.search(body):
                fail("Ein Schritt", path, f"{full} uses beginBatch() – Store::Transaction write(…) before the first read, write.end(ok)")
            if full in ONE_STEP_NOT_NEEDED:
                continue
            first_write = min([m.start() for m in STEP_WRITE.finditer(body)] + [at for at, c in calls(full, body) if c in writes], default=None)
            if first_write is None:
                continue
            all_reads = [m.start() for m in STEP_READ.finditer(body)] + [at for at, c in calls(full, body) if c in reads and c not in writes]
            all_writes = [m.start() for m in STEP_WRITE.finditer(body)] + [at for at, c in calls(full, body) if c in writes]
            if len(all_writes) == 1 and not all_reads:
                continue       # one write and nothing read: a step already
            begun = STEP_BEGIN.search(body)
            if not begun or begun.start() > min(all_reads + all_writes):
                fail("Ein Schritt", path, f"{full} reads and writes without one transaction around both (Store::Transaction before the first read)")
    for full in ONE_STEP_NOT_NEEDED:
        if bodies and full not in bodies:
            fail("Ein Schritt", "tools/dev/check-rules.py", f"{full} in ONE_STEP_NOT_NEEDED does not exist any more")


# ---------------------------------------------------------------- forms (OP-108, OP-110)
#
# A form with a draft of a record saves only what its user changed: another device may have changed
# the rest while it was open. And a save that did not work is never taken for one that did.

FORM_DRAFT = re.compile(r"\bproperty var draft\b")
FORM_SAVE = re.compile(r"\bData\.(update|updatePiece|saveForm|saveLesson)\s*\(")
# Sheet.saveForm: asks for what belongs together (day and time, whose a reminder is) as well
FORM_BY_SHEET = re.compile(r"(?<![.\w])saveForm\s*\(")


def check_forms():
    for path in sorted((ROOT / "qml").rglob("*.qml")):
        text = without_comments(path.read_text(encoding="utf-8"))
        name = path.relative_to(ROOT).as_posix()
        if not FORM_DRAFT.search(text):
            continue
        saves = FORM_SAVE.search(text) or FORM_BY_SHEET.search(text)
        if saves and not re.search(r"\bloaded = [^\n]*\bfields\(\)", text):
            fail("Formular", name, "loaded is not what the form would have sent when it was opened (loaded = fields()): what it "
                                   "proposed or trimmed would count as a change by its user")
        for m in FORM_SAVE.finditer(text):
            if m.group(1) == "update":
                fail("Formular", name, "Data.update(…) in a form – saveForm(editor, …) of Sheet.qml, which shows what was changed "
                                       "elsewhere of fields that belong together (Schema::together)")
                continue
            depth, end = 1, m.end()
            while end < len(text) and depth:
                depth += {"(": 1, ")": -1}.get(text[end], 0)
                end += 1
            call = text[m.start():end]
            if "loaded" not in call or (m.group(1) not in ("saveLesson", "saveForm") and "Data.changedFields(" not in call):
                fail("Formular", name, f"Data.{m.group(1)}(…) sends the whole draft – Data.changedFields(loaded, fields), so that "
                                       "what another device changed meanwhile stays")
            before = text[max(0, m.start() - 60):m.start()]
            if not re.search(r"(?:if\s*\([^\n]*|=\s*|\?\s*!?|!)$", before):
                fail("Formular", name, f"the answer of Data.{m.group(1)}(…) is not looked at – notSaved() keeps the window with what was typed")


# ---------------------------------------------------------------- the gate (decision 19.12.2026)

GATE = "gateAllows("
# Functions that write notes or plans and need no gate, each with its reason. A new one without
# the gate fails until it stands here – the question is asked when it is built, not in a review.
GATE_NOT_NEEDED = {
    "addNote": "a new note: nothing was loaded (a copy's source is asked with sourceNowPrivate)",
    "postponePlan": "moves a plan to the next lesson; joins texts read now, nothing from a window",
    "planInto": "the plan of a lesson's day for savePlan (a new text), postponePlan (a text read now) and finishPlan (asked the gate for its plan); joined with the text there as it is now",
    "setNoteVisibility": "writes only the switch the window changed, never a text",
    "keepNotePrivate": "only makes private (the safe direction)",
    "appendToNote": "adds a block to the note of the day as it is now (planToTasks asked the gate for its plan); updateNote asks the gate again",
}
# QML calls of gated functions with the number of arguments they need (the last is the loaded
# text): a call without it would fail only at run time, silently
# index of the loaded text (or texts) in each of them
GATED_LOADED = {"updateNote": 4, "savePlan": 5, "finishPlan": 3, "planToNote": 4, "planToTasks": 5, "planIntoNote": (4, 5)}
GATED_CALLS = {"updateNote": 6, "savePlan": 6, "finishPlan": 4, "planToNote": 5, "planToTasks": 6, "planIntoNote": 7}
NOTE_OR_PLAN_WRITE = re.compile(r'm_store->(update|create)\(\s*u"(note|plan)"_s')


GATE_OBEYED = re.compile(r"if\s*\(\s*!\s*gateAllows\s*\((?:[^()]|\([^()]*\))*\)\s*\)\s*(?:\{\s*)?return\b(?!\s+true\b)")


GATE_TRANSACTION = re.compile(r"\b(?:Qupil::)?Store::Transaction\s+\w+\s*\(\s*m_store\s*\)\s*;")


def function_spans(text, cls="DataService"):
    """(name, start, end) of the body of every function of \a cls in \a text."""
    out = []
    for m in re.finditer(r"\b" + cls + r"::(\w+)\(", text):
        brace = text.find("{", m.end())
        semi = text.find(";", m.end())
        if brace < 0 or (0 <= semi < brace and ")" not in text[m.end():semi]):
            continue
        depth, i = 0, brace
        while i < len(text):
            depth += {"{": 1, "}": -1}.get(text[i], 0)
            if depth == 0:
                break
            i += 1
        out.append((m.group(1), brace, i + 1))
    return out


def function_bodies(text, cls="DataService"):
    """(name, body) of every function of \a cls defined in \a text (comments already removed)."""
    out = []
    for m in re.finditer(r"\b" + cls + r"::(\w+)\(", text):
        brace = text.find("{", m.end())
        semi = text.find(";", m.end())
        if brace < 0 or (0 <= semi < brace and ")" not in text[m.end():semi]):
            continue
        depth, i = 0, brace
        while i < len(text):
            depth += {"{": 1, "}": -1}.get(text[i], 0)
            if depth == 0:
                break
            i += 1
        out.append((m.group(1), text[brace:i + 1]))
    return out


def call_args(text, start):
    """Top-level arguments of the call whose '(' is at \a start (strings and nesting respected)."""
    depth, i, args, cur, quote = 0, start, [], "", None
    while i < len(text):
        c = text[i]
        if quote:
            cur += c
            if c == "\\":
                cur += text[i + 1] if i + 1 < len(text) else ""
                i += 1
            elif c == quote:
                quote = None
        elif c in "\"'":
            quote = c
            cur += c
        elif c in "([{":
            depth += 1
            if depth > 1:
                cur += c
        elif c in ")]}":
            depth -= 1
            if depth == 0:
                args.append(cur)
                break
            cur += c
        elif c == "," and depth == 1:
            args.append(cur)
            cur = ""
        else:
            cur += c
        i += 1
    return [a for a in args if a.strip()] if len(args) > 1 or (args and args[0].strip()) else []


def check_gate():
    """Every function that writes a note or plan calls the gate or says why it needs none, and
    every QML call of a gated function passes the loaded text (decision 19.12.2026)."""
    for path in sorted((ROOT / "src/app").glob("DataService*.cpp")):
        text = without_comments(path.read_text(encoding="utf-8"))
        # The same text with every string literal blanked (same length): the gate only in a string
        # counts for nothing; the writes are found in the text with its strings (review round 7)
        blank = re.sub(r'"(?:\\.|[^"\\\n])*"', lambda m: '"' + " " * (len(m.group(0)) - 2) + '"', text)
        for name, start, end in function_spans(blank):
            sig = text[text.rfind("DataService::" + name + "(", 0, start):start]
            params = {re.split(r"\s*=", p.strip())[0].split()[-1].lstrip("&*")
                      for p in sig[sig.find("(") + 1:sig.rfind(")")].split(",") if p.strip()}
            # The loaded text read now would let every old window through (fresh check, round 8)
            # … the gate gets the loaded text as the caller gave it: one of the function's parameters
            # (a row read in the function – get(…) or its content – would let old windows through;
            # fresh checks before rounds 8 and 9)
            for call in re.finditer(r"\bgateAllows\s*\(", text[start:end]):
                args = call_args(text[start:end], call.end() - 1)
                if len(args) >= 4 and args[3].strip() not in params:
                    fail("Türsteher", path.relative_to(ROOT).as_posix(),
                         f"{name} gives the gate {args[3].strip()!r} instead of its loaded parameter")
            if name in GATE_NOT_NEEDED:
                continue
            write = NOTE_OR_PLAN_WRITE.search(text, start, end)
            # Writing through a gated function counts as writing (review round 8: planToTasks
            # writes through finishPlan); calling itself (savePlan joins into a plan) does not
            through = None
            for callee in GATED_CALLS:
                if callee == name:
                    continue
                m = re.search(r"(?:(?<![\w.>:])|(?<=this->)|(?<=DataService::))" + callee + r"\s*\(", blank[start:end])
                if m and (through is None or m.start() + start < through[1]):
                    through = (callee, m.start() + start)
            if not write and not through:
                continue
            first = min(p for p in [write.start() if write else None, through[1] if through else None] if p is not None)
            # Asked and obeyed before the first write: "if (!gateAllows(…)) return" ahead of it (a
            # call whose result is dropped, an empty if, "return true", or one after the write
            # proves nothing – fresh check and review rounds 7, 8)
            gate = GATE_OBEYED.search(blank, start, end)
            # … and in one step with the write: the sync writes from its own connection, a gate asked
            # before the transaction would speak of a state that is gone (after review round 13)
            begun = GATE_TRANSACTION.search(blank, start, end)
            if gate and (not begun or begun.start() > gate.start()):
                fail("Türsteher", path.relative_to(ROOT).as_posix(),
                     f"{name} asks the gate outside the transaction – begin it before (Qupil::Store::Transaction write(m_store);)")
            if not gate or gate.start() > first:
                how = f" through {through[0]}" if through and (not write or through[1] < write.start()) else ""
                fail("Türsteher", path.relative_to(ROOT).as_posix(),
                     f"{name} writes a note or plan{how} without the gate (if (!gateAllows(…)) return before the first write) – call it, or add it with a reason to GATE_NOT_NEEDED")
    for path in sorted((ROOT / "qml").glob("**/*.qml")):
        text = without_comments(path.read_text(encoding="utf-8"))
        # The general writers would pass by the gate
        for m in re.finditer(r"\bData\.(update|create|remove)\s*\(\s*[\"'](note|plan)[\"']", text):
            line = text.count("\n", 0, m.start()) + 1
            fail("Türsteher", f"{path.relative_to(ROOT).as_posix()}:{line}",
                 f"Data.{m.group(1)}(\"{m.group(2)}\", …) passes by the gate – use the note/plan functions")
        # The loaded text read now (Data.get) would let every old window through (fresh check, round 8)
        for m in re.finditer(r"\bData\.(gateAllows|gateRefusal)\s*\(", text):
            args = call_args(text, m.end() - 1)
            if len(args) >= 4 and "Data.get(" in args[3]:
                line = text.count("\n", 0, m.start()) + 1
                fail("Türsteher", f"{path.relative_to(ROOT).as_posix()}:{line}",
                     f"Data.{m.group(1)} gets the text read now (Data.get) instead of the one the window loaded")
        for m in re.finditer(r"\bData\.(" + "|".join(GATED_CALLS) + r")\s*\(", text):
            args = call_args(text, m.end() - 1)
            where = GATED_LOADED[m.group(1)]   # planIntoNote: the plan's and the note's loaded text
            loaded = " ".join(args[i] for i in (where if isinstance(where, tuple) else (where,)) if i < len(args))
            if "Data.get(" in loaded:
                line = text.count("\n", 0, m.start()) + 1
                fail("Türsteher", f"{path.relative_to(ROOT).as_posix()}:{line}",
                     f"Data.{m.group(1)} gets the text read now (Data.get) instead of the one the window loaded")
            n = len(args)
            if n != GATED_CALLS[m.group(1)]:
                line = text.count("\n", 0, m.start()) + 1
                fail("Türsteher", f"{path.relative_to(ROOT).as_posix()}:{line}",
                     f"Data.{m.group(1)} with {n} arguments, needs {GATED_CALLS[m.group(1)]} (the last: the text as loaded)")


def check_file_dialogs():
    """Every file or folder dialog is an AppFileDialog / AppFolderDialog, opened with pick() (it
    notes which data the file is for; review round 12)."""
    # The two dialogs themselves: no test can open the system's dialog twice, so the rule reads
    # that pick() notes the data before it opens, and that a file is only used for those (OP-66)
    for name, selected in (("AppFileDialog", "selectedFile"), ("AppFolderDialog", "selectedFolder")):
        for path in sorted((ROOT / "qml").glob(f"**/{name}.qml")):
            rel = path.relative_to(ROOT).as_posix()
            text = re.sub(r"\s+", " ", without_comments(path.read_text(encoding="utf-8"), strings=True))
            if "function pick() { noteAsked() open() }" not in text:
                fail("Dateiauswahl", rel, f"{name}.pick() must note the data first, then open: noteAsked(), open()")
            if "function noteAsked() { askedFor = App.dataGeneration }" not in text:
                fail("Dateiauswahl", rel, f"{name}.noteAsked() must keep App.dataGeneration")
            if f"onAccepted: askedFor === App.dataGeneration ? chosen({selected}) : dropped()" not in text:
                fail("Dateiauswahl", rel, f"{name} must hand on a file only for the data it was asked for")
    for path in sorted((ROOT / "qml").glob("**/*.qml")):
        if path.name in ("AppFileDialog.qml", "AppFolderDialog.qml"):
            continue
        rel = path.relative_to(ROOT).as_posix()
        text = without_comments(path.read_text(encoding="utf-8"))
        for m in re.finditer(r"(?<![\w.])(FileDialog|FolderDialog)\s*\{", text):
            line = text.count("\n", 0, m.start()) + 1
            fail("Dateiauswahl", f"{rel}:{line}", f"{m.group(1)} instead of App{m.group(1)} (a file must belong to the data open when it was asked for)")
        for m in re.finditer(r"\bApp(?:File|Folder)Dialog\s*\{\s*(?:[^{}]*?\bid\s*:\s*(\w+))", text):
            ident = m.group(1)
            for o in re.finditer(r"\b" + ident + r"\.open\s*\(", text):
                line = text.count("\n", 0, o.start()) + 1
                fail("Dateiauswahl", f"{rel}:{line}", f"{ident}.open() takes no note of the data – use {ident}.pick()")


# Worker threads that do not go through BackgroundWork.h, each with why the data cannot change
WORKER_THREADS_ELSEWHERE = {
    "src/app/AppController.cpp": (1, "take-over: m_busy refuses every switch until it is done"),
    "src/app/DocumentService.cpp": (1, "conversion: rewrites only if the stored text is still the same (mayRewrite)"),
    "src/app/Metronome.cpp": (2, "the audio thread of the metronome: it touches no data"),
}


def check_worker_threads():
    """Every worker thread goes through src/app/BackgroundWork.h: it holds the open data or drops
    its result after a switch (review round 13)."""
    src = ROOT / "src"
    if not src.is_dir():
        return
    for path in sorted(list(src.glob("**/*.cpp")) + list(src.glob("**/*.h")) + list(src.glob("**/*.mm"))):
        rel = path.relative_to(ROOT).as_posix()
        if rel == "src/app/BackgroundWork.h":
            continue
        text = without_comments(path.read_text(encoding="utf-8", errors="replace"))
        found = list(re.finditer(r"QThread::create|QtConcurrent::|std::thread\b|std::async\b|QThreadPool|new QThread\b|moveToThread\s*\(", text))
        if rel in WORKER_THREADS_ELSEWHERE:
            allowed = WORKER_THREADS_ELSEWHERE[rel][0]
            if len(found) > allowed:
                fail("Hintergrundarbeit", rel, f"{len(found)} worker threads in {rel}, {allowed} allowed")
        else:
            for m in found:
                line = text.count("\n", 0, m.start()) + 1
                fail("Hintergrundarbeit", f"{rel}:{line}", f"{m.group(0)} outside BackgroundWork.h (its result could reach other data)")
        # A worker without the app neither holds the data nor drops its result
        for m in re.finditer(r"\binWorker(?:ForData)?\s*<(?:[^<>]|<[^<>]*>)*>\s*\(\s*(?:nullptr|NULL|0)\s*,", text):
            line = text.count("\n", 0, m.start()) + 1
            fail("Hintergrundarbeit", f"{rel}:{line}", "inWorker without the app holds nothing")


#: Every place where a decision about replacing the data changes takes back a replace that is
#: still loading (review round 16): file -> (class, functions)
REPLACE_DECISIONS = {
    "src/app/SyncController.cpp": ("SyncController", ["disconnectNextcloud", "fetchUserId", "resetAll"]),
    "src/app/WifiController.cpp": ("WifiController", ["resolveJoin", "forget", "resetAll", "setEnabled", "addPeer"]),
}
REPLACE_BY = {"SyncController": "Nextcloud", "WifiController": "Wifi"}
# Returns that may stand before it: nothing changed yet
REPLACE_RETURNS = {
    "setEnabled": ["if (on == m_enabled) return;"],
    "fetchUserId": ["if (account != m_accountGeneration) return;"],
}
REPLACE_JOINS = {
    "src/app/SyncController.cpp": ("SyncController", "setPassword"),
    "src/app/WifiController.cpp": ("WifiController", "resolveJoin"),
}
REPLACE_GUARDS = {
    "setPassword": "if (!connected() || password.isEmpty() || m_busy || m_app->testMode()) return;",
}
# The functions that load the data to replace with
REPLACE_STARTS = {
    "src/app/SyncController.cpp": ("SyncController", "setPassword"),
    "src/app/WifiController.cpp": ("WifiController", "replaceByPeer"),
}


def check_replace_decisions():
    """A replace that is still loading does not swap after the decision changed: each listed
    function calls cancelReplace() (review round 16)."""
    for rel, (cls, names) in REPLACE_DECISIONS.items():
        path = ROOT / rel
        if not path.is_file():
            continue
        # Without strings: a call named in a message is no call
        found = function_bodies(without_comments(path.read_text(encoding="utf-8", errors="replace"), strings=True), cls)
        for name in names:
            matching = [b for n, b in found if n == name]
            body = matching[0] if matching else None
            if len(matching) > 1:
                fail("Ersetzen", rel, f"{cls}::{name} is defined more than once: the rule cannot tell which one decides")
            elif body is None:
                fail("Ersetzen", rel, f"{cls}::{name} not found (it decides about replacing)")
                continue
            # With its own way of syncing: the other one's replace goes on (OP-80)
            call = re.search(r"\bcancelReplace\s*\(\s*AppController::ReplaceBy::%s\s*\)" % REPLACE_BY[cls], body)
            if not call:
                fail("Ersetzen", rel, f"{cls}::{name} changes the decision without cancelReplace({REPLACE_BY[cls]})")
                continue
            # Under a condition it is taken back only sometimes; the listed ones have their block
            ahead = body[:call.start()].rstrip()
            ahead = re.sub(r"m_app\s*->$", "", ahead).rstrip()
            depth = ahead.lstrip().removeprefix("{").count("{") - ahead.count("}")
            if (ahead and ahead[-1] not in "{};") or depth > (1 if name in REPLACE_RETURNS else 0):
                fail("Ersetzen", rel, f"{cls}::{name} changes the decision without cancelReplace({REPLACE_BY[cls]}) in every case")
                continue
            # A return before it would pass it over; only the listed ones, where nothing is decided
            before = " ".join(body[:call.start()].split())
            for known in REPLACE_RETURNS.get(name, []):
                before = before.replace(known, "")
            if re.search(r"\breturn\b", before):
                fail("Ersetzen", rel, f"{cls}::{name} can return before cancelReplace()")
    # How the data go together is one question, whichever way they come: the newest answer counts
    for rel, (cls, name) in REPLACE_JOINS.items():
        path = ROOT / rel
        if not path.is_file():
            continue
        other = "Wifi" if REPLACE_BY[cls] == "Nextcloud" else "Nextcloud"
        found = function_bodies(without_comments(path.read_text(encoding="utf-8", errors="replace"), strings=True), cls)
        for body in [b for n, b in found if n == name] or [""]:
            # Before the loading begins, not under a condition, no return before it but the guard
            # at the top (nothing is decided there)
            call = re.search(r"([{};])\s*m_app\s*->\s*cancelReplace\s*\(\s*AppController::ReplaceBy::%s\s*\)" % other, body)
            before = body[:call.start(1)] if call else ""
            guard = REPLACE_GUARDS.get(name, "")
            if (not call or re.search(r"\breturn\b|\binWorker\s*<", " ".join((before + ";").split()).replace(guard, ""))
                    or before.lstrip().removeprefix("{").count("{") > before.count("}")):
                fail("Ersetzen", rel, f"{cls}::{name} leaves the other way's replace running")
    # The ticket is taken in the GUI thread before the loading starts, and the loading holds the
    # data (inWorker, not inWorkerForData): else a change in between would be swapped away (OP-70, 79)
    for rel, (cls, name) in REPLACE_STARTS.items():
        path = ROOT / rel
        if not path.is_file():
            continue
        found = function_bodies(without_comments(path.read_text(encoding="utf-8", errors="replace"), strings=True), cls)
        for body in [b for n, b in found if n == name] or [""]:
            ticket = re.search(r"\bbeginReplace\s*\(\s*AppController::ReplaceBy::%s\s*\)" % REPLACE_BY[cls], body)
            work = re.search(r"\binWorker\s*<", body)
            if not ticket or not work or work.start() < ticket.start():
                fail("Ersetzen", rel, f"{cls}::{name} takes no ticket (beginReplace) before it loads in inWorker")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--base", help="also warn when a data path changed since BASE without a test using it")
    ap.add_argument("--strict", action="store_true", help="with --base: a data path without test is an error")
    ap.add_argument("--skip-commit-check", action="store_true",
                    help="do not check commits named as evidence (only for a shallow build checkout, CTest)")
    args = ap.parse_args()
    if args.strict and not args.base:   # strict without a base would check no data path (review round 5)
        ap.error("--strict needs --base REF")
    global SKIP_COMMIT_CHECK
    SKIP_COMMIT_CHECK = args.skip_commit_check
    check_text_touch()
    check_release_limits()
    check_open_points()
    check_reports()
    check_write_paths()
    check_gate()
    check_one_step()
    check_forms()
    check_file_dialogs()
    check_worker_threads()
    check_replace_decisions()
    if args.base:
        warn_core_without_tests(args.base, args.strict)
    for p in problems:
        print(p)
    print(f"rules: {'FAILED' if problems else 'ok'} ({len(problems)} problem(s))")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
