#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Qupil contributors
# SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
"""Counter-tests of tools/dev/check-rules.py (review round 2, 18.12.2026): reports that must fail.

    python3 -I tools/dev/test_check_rules.py      # exit 1 when the checker lets one through

Each case builds a small made-up repository (invented data only) in a temporary folder, runs
the checker's functions on it and compares the problems found with what is expected.
"""
import importlib.util
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent

GUIDELINES = """# Leitlinien (Beispiel)
<!-- abgleich-start -->
- `A-1` Erste Regel
- `A-2` Zweite Regel
<!-- abgleich-end -->
"""

POINTS = """# Offene Punkte (Beispiel)

- OP-01 | Ziel: Phase 3 | Stand: erledigt | Beispielpunkt (Herkunft)
- OP-02 | Ziel: Phase 3 | Stand: verschoben | Zweiter Punkt (Herkunft)
- OP-10 | Ziel: Phase 4 | Stand: offen | Später (Herkunft)
"""

TESTS = """// invented
void lessonKeepsItsDay() {}
void archiveKeepsEverything() {}
// lessonOnlyInAComment: named here, defined nowhere
const char *fake = "void lessonOnlyInAString() {}";
"""


def good_report(commit):
    return f"""# Prüfbericht Phase 3 (Beispiel)

Bitte prüft den ganzen neuen Code in der Tiefe.

## Offene Punkte

- OP-01 | Stand: erledigt | Nachweis: `lessonKeepsItsDay` in Commit `{commit}`
- OP-02 | Stand: verschoben | Grund: braucht Phase 5 (Entscheidung des Nutzers am 18.12.2026)


## Vorprüfung durch einen frischen Agenten

Ein frischer Agent ohne Kenntnis der Arbeit hat alles Neue geprüft. 2 Befunde, beide repariert
(`lessonKeepsItsDay`); einer war keiner.

## Abgleich mit den Leitlinien

| Schlüssel | Regel | Wie erfüllt | Nachweis |
|---|---|---|---|
| `A-1` | Erste Regel | roter Test vor dem Code | `lessonKeepsItsDay`, Commit `{commit}` |
| `A-2` | Zweite Regel | nicht berührt | nicht anwendbar: diese Änderung hat keine Daten |
"""


def load_checker():
    spec = importlib.util.spec_from_file_location("check_rules", HERE / "check-rules.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def git(root, *args):
    return subprocess.run(["git", "-c", "user.name=Test", "-c", "user.email=test@example.org", *args], cwd=root,
                          capture_output=True, text=True, check=True).stdout.strip()


def make_repo(root, report_name="2026-12-18-phase-3-beispiel.md", report=None, points=POINTS):
    (root / ".qupil-wissen/themen").mkdir(parents=True)
    (root / ".qupil-wissen/pruefberichte").mkdir(parents=True)
    (root / "tests").mkdir()
    (root / "src/app").mkdir(parents=True)
    (root / ".qupil-wissen/themen/qupil2-entwicklungsleitlinien.md").write_text(GUIDELINES, encoding="utf-8")
    (root / ".qupil-wissen/themen/qupil2-offene-punkte.md").write_text(points, encoding="utf-8")
    (root / "tests/tst_example.cpp").write_text(TESTS, encoding="utf-8")
    (root / "src/app/Practice.cpp").write_text("int Practice::a() { return Practice::b(); }\n", encoding="utf-8")
    git(root, "init", "-q")
    git(root, "add", "-A")
    git(root, "commit", "-q", "-m", "base")
    commit = git(root, "rev-parse", "--short=8", "HEAD")
    text = report(commit) if callable(report) else (report if report is not None else good_report(commit))
    (root / ".qupil-wissen/pruefberichte" / report_name).write_text(text, encoding="utf-8")
    return commit


def run(root, base=None, strict=False, skip_commits=False, extra=()):
    c = load_checker()
    c.ROOT = root
    c.KNOWLEDGE = root / ".qupil-wissen"
    c.SKIP_COMMIT_CHECK = skip_commits
    c.problems.clear()
    c.check_open_points()
    c.check_reports()
    for name in extra:   # the checks that need more of a repository than a report
        getattr(c, name)()
    if base:
        c.warn_core_without_tests(base, strict)
    return list(c.problems)


CASES = []


def case(name, expect):
    """expect: '' (must pass) or a text that one of the problems must contain"""
    def wrap(f):
        CASES.append((name, expect, f))
        return f
    return wrap


@case("a correct report passes", "")
def _(root):
    make_repo(root)


@case("a point named only in prose fails", "OP-01 (target phase 3) is not named")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace(
        f"- OP-01 | Stand: erledigt | Nachweis: `lessonKeepsItsDay` in Commit `{c}`\n", "") + "\nOP-01 ist noch zu untersuchen.\n")


@case("OP-010 does not count for OP-01", "OP-01 (target phase 3) is not named")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace("- OP-01 |", "- OP-010 |"))


@case("a report renamed without its phase fails", "name it JJJJ-MM-TT-phase-N-thema.md")
def _(root):
    make_repo(root, report_name="2026-12-18-beispiel.md")


@case("a done point needs a report of its phase", "OP-01 is done, but phase 3 has no report")
def _(root):
    make_repo(root, report_name="2026-12-18-beispiel.md")


@case("a malformed point in the list fails", "line does not follow")
def _(root):
    make_repo(root, points=POINTS + "– OP-99 | Ziel: Phase 4 | offen\n")


@case("a point named in a review request must stand in the list", "OP-77 is named here, but not in")
def _(root):
    make_repo(root)
    folder = root / ".qupil-wissen/pruefauftraege"
    folder.mkdir(parents=True, exist_ok=True)
    (folder / "phase-4-entwurf.md").write_text("Verbundene Karten kommen in Phase 7 (OP-77).\n", encoding="utf-8")


@case("a number used twice fails", "OP-10 used twice")
def _(root):
    make_repo(root, points=POINTS + "- OP-10 | Ziel: Phase 4 | Stand: offen | doppelt (Herkunft)\n")


@case("'offen' is no state in a report", "needs '- OP-NN | Stand: erledigt")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace("- OP-02 | Stand: verschoben | Grund: braucht Phase 5 "
                                                            "(Entscheidung des Nutzers am 18.12.2026)",
                                                            "- OP-02 | Stand: offen | wird noch gemacht"))


@case("postponing without the user's decision fails", "postponing is the user's decision")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace("(Entscheidung des Nutzers am 18.12.2026)", "(später)"))


@case("a state that differs from the list fails", "'erledigt' here, 'verschoben' in the list")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace(
        "- OP-02 | Stand: verschoben | Grund: braucht Phase 5 (Entscheidung des Nutzers am 18.12.2026)",
        "- OP-02 | Stand: erledigt | Nachweis: `archiveKeepsEverything` geprüft"))


@case("a made-up test name fails", "`lessonNeverClosesTwice` is no test")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace("Nachweis: `lessonKeepsItsDay`", "Nachweis: `lessonNeverClosesTwice`"))


@case("a made-up commit fails", "commit deadbeef0 does not exist")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace(f"in Commit `{c}`", "in Commit `deadbeef0`"))


@case("the Abgleich heading only in a code block fails", "no section '## Abgleich mit den Leitlinien'")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace("## Abgleich mit den Leitlinien",
                                                            "```\n## Abgleich mit den Leitlinien\n```"))


@case("an Abgleich row without evidence fails", "Abgleich A-1: no evidence")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace(
        f"| `A-1` | Erste Regel | roter Test vor dem Code | `lessonKeepsItsDay`, Commit `{c}` |",
        "| `A-1` | Erste Regel | erfüllt | – |"))


@case("a missing Abgleich row fails", "Abgleich: no row for A-2")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace(
        "| `A-2` | Zweite Regel | nicht berührt | nicht anwendbar: diese Änderung hat keine Daten |\n", ""))


def dated_key(root, since):
    make_repo(root)   # the report is of 2026-12-18
    (root / ".qupil-wissen/themen/qupil2-entwicklungsleitlinien.md").write_text(GUIDELINES.replace(
        "<!-- abgleich-end -->", f"- `A-3` Dritte Regel (Berichte ab {since})\n<!-- abgleich-end -->"), encoding="utf-8")


@case("a rule that came after the report asks nothing of it", "")
def _(root):
    dated_key(root, "2026-12-19")


@case("a rule from the day of the report counts", "Abgleich: no row for A-3")
def _(root):
    dated_key(root, "2026-12-18")


@case("'nicht anwendbar' without a reason fails", "'nicht anwendbar' needs a reason")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace("nicht anwendbar: diese Änderung hat keine Daten",
                                                            "nicht anwendbar"))


@case("'ganzen neuen Code' only in a quote fails", "no request to review the whole new code")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace("Bitte prüft den ganzen neuen Code in der Tiefe.",
                                                            "> Früher hieß es: den ganzen neuen Code prüfen."))


@case("a data path with an unrelated test fails (strict)", "src/app/Practice.cpp (Practice)")
def _(root):
    make_repo(root)
    base = git(root, "rev-parse", "HEAD")
    (root / "src/app/Practice.cpp").write_text("int Practice::a() { return 2; }\n", encoding="utf-8")
    (root / "tests/tst_other.cpp").write_text("void somethingElse() {}\n", encoding="utf-8")
    git(root, "add", "-A")
    git(root, "commit", "-q", "-m", "change")
    return {"base": base, "strict": True}


@case("a data path with a test that uses it passes (strict)", "")
def _(root):
    make_repo(root)
    base = git(root, "rev-parse", "HEAD")
    (root / "src/app/Practice.cpp").write_text("int Practice::a() { return 2; }\n", encoding="utf-8")
    (root / "tests/tst_practice.cpp").write_text("void t() { Practice::a(); }\n", encoding="utf-8")
    git(root, "add", "-A")
    git(root, "commit", "-q", "-m", "change")
    return {"base": base, "strict": True}


def nested_repo(root, test):
    """A header whose class has a struct inside that is named more often than the class itself"""
    make_repo(root)
    base = git(root, "rev-parse", "HEAD")
    (root / "src/app/Practice.h").write_text(
        "class Practice\n{\n    struct Marks { enum Change { None }; };\n"
        "    Marks::Change a();\n    Marks::Change b();\n};\n", encoding="utf-8")
    (root / "tests/tst_x.cpp").write_text(test, encoding="utf-8")
    git(root, "add", "-A")
    git(root, "commit", "-q", "-m", "change")
    return {"base": base, "strict": True}


@case("a struct inside a class is not the file's class", "")
def _(root):
    return nested_repo(root, "void t() { Practice p; }\n")


@case("a header with a struct inside still needs its class tested", "src/app/Practice.h (Practice)")
def _(root):
    return nested_repo(root, "void t() { other(); }\n")


# ---------------------------------------------------------------- review round 3: what still got through


@case("a reference `x` fails", "`x` is no test, UI case")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace("Nachweis: `lessonKeepsItsDay` in Commit", "Nachweis: `x` und `lessonKeepsItsDay` in Commit"))


@case("a made-up name with underscores fails", "`does_not_exist` is no test")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace("Nachweis: `lessonKeepsItsDay` in Commit", "Nachweis: `does_not_exist` in Commit"))


@case("a test named only in a comment fails", "`lessonOnlyInAComment` is no test")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace("Nachweis: `lessonKeepsItsDay` in Commit", "Nachweis: `lessonOnlyInAComment` in Commit"))


@case("done with a commit only (no test) fails", "done needs a test or UI case")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace("Nachweis: `lessonKeepsItsDay` in Commit", "Nachweis: Commit"))


@case("an old phase report does not count", "OP-01 is done, but phase 3 has no report")
def _(root):
    make_repo(root, report_name="2026-12-18-beispiel.md",
              report=lambda c: good_report(c).replace("Bitte prüft", "Phase: keine\n\nBitte prüft"))
    (root / ".qupil-wissen/pruefberichte/2025-01-01-phase-3-alt.md").write_text("# alt\nOP-01 OP-02\n", encoding="utf-8")


@case("an Abgleich row in prose only fails", "Abgleich A-1: name at least one")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace(
        f"| `A-1` | Erste Regel | roter Test vor dem Code | `lessonKeepsItsDay`, Commit `{c}` |",
        "| `A-1` | Erste Regel | erfüllt | erfüllt und sorgfältig geprüft |"))


@case("an Abgleich key twice fails", "Abgleich: A-2 twice")
def _(root):
    make_repo(root, report=lambda c: good_report(c) + "| `A-2` | Zweite Regel | noch einmal | nicht anwendbar: doppelt eingetragen |\n")


@case("a shallow clone checks no commit silently", "shallow clone or no git")
def _(root):
    src = root / "src-repo"
    src.mkdir()
    make_repo(src)
    git(src, "add", "-A")
    git(src, "commit", "-q", "-m", "report")
    git(root, "clone", "-q", "--depth", "1", f"file://{src}", "shallow")
    return {"root": root / "shallow"}


@case("… unless the run says so (CTest in a shallow build checkout)", "")
def _(root):
    src = root / "src-repo"
    src.mkdir()
    make_repo(src)
    git(src, "add", "-A")
    git(src, "commit", "-q", "-m", "report")
    git(root, "clone", "-q", "--depth", "1", f"file://{src}", "shallow")
    return {"root": root / "shallow", "skip_commits": True}


@case("a class named only in a test's comment counts as no test (strict)", "src/app/Practice.cpp (Practice)")
def _(root):
    make_repo(root)
    base = git(root, "rev-parse", "HEAD")
    (root / "src/app/Practice.cpp").write_text("int Practice::a() { return 3; }\n", encoding="utf-8")
    (root / "tests/tst_other.cpp").write_text("// Practice is tested elsewhere\nvoid t() {}\n", encoding="utf-8")
    git(root, "add", "-A")
    git(root, "commit", "-q", "-m", "change")
    return {"base": base, "strict": True}


@case("a commit line 'No-test: Class – reason' allows it (strict)", "")
def _(root):
    make_repo(root)
    base = git(root, "rev-parse", "HEAD")
    (root / "src/app/Practice.cpp").write_text("int Practice::a() { return 4; }\n", encoding="utf-8")
    git(root, "add", "-A")
    git(root, "commit", "-q", "-m", "Rename only\n\nNo-test: Practice – a pure rename, no behaviour changes")
    return {"base": base, "strict": True}


# ---------------------------------------------------------------- review round 4: what still got through


@case("an Abgleich reference in another column is no evidence", "Abgleich A-1: name at least one")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace(
        f"| `A-1` | Erste Regel | roter Test vor dem Code | `lessonKeepsItsDay`, Commit `{c}` |",
        "| `A-1` | Erste Regel | `lessonKeepsItsDay` | erfüllt und sorgfältig geprüft |"))


@case("a section inside an HTML comment counts for nothing", "no section '## Offene Punkte'")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace("## Offene Punkte", "<!--\n## Offene Punkte")
                                                   .replace("## Abgleich mit den Leitlinien", "-->\n## Abgleich mit den Leitlinien"))


@case("strict fails when the base cannot be compared", "could not compare with no-such-base")
def _(root):
    make_repo(root)
    return {"base": "no-such-base", "strict": True}


@case("a class named only in a test's string counts as no test (strict)", "src/app/Practice.cpp (Practice)")
def _(root):
    make_repo(root)
    base = git(root, "rev-parse", "HEAD")
    (root / "src/app/Practice.cpp").write_text("int Practice::a() { return 5; }\n", encoding="utf-8")
    (root / "tests/tst_other.cpp").write_text('void t() { qWarning() << "Practice"; }\n', encoding="utf-8")
    git(root, "add", "-A")
    git(root, "commit", "-q", "-m", "change")
    return {"base": base, "strict": True}


@case("TextTouch only in a comment fails", "text input without TextTouch")
def _(root):
    make_repo(root)
    (root / "qml").mkdir()
    (root / "qml/Bad.qml").write_text("Item {\n    TextArea {\n        // TextTouch\n    }\n}\n", encoding="utf-8")
    return {"extra": ["check_text_touch"]}


@case("a TextTouch element passes", "")
def _(root):
    make_repo(root)
    (root / "qml").mkdir()
    (root / "qml/Good.qml").write_text("Item {\n    TextArea {\n        TextTouch { }\n    }\n}\n", encoding="utf-8")
    return {"extra": ["check_text_touch"]}


@case("a commented release version does not count", "productive Schema::Version must stay 8")
def _(root):
    make_repo(root)
    (root / "src/core").mkdir(parents=True)
    (root / "src/core/Schema.h").write_text("// constexpr int Version = 8;\nconstexpr int Version = 9;\n", encoding="utf-8")
    (root / "src/core/FolderSync.h").write_text("constexpr int Version = 2;\n", encoding="utf-8")
    return {"extra": ["check_release_limits"]}


PRACTICE_H = "class Practice {\npublic:\n    bool addThing(int a);\n    int count() const;\nprivate:\n    void hidden();\n};\n"
SCREEN_CPP = ("bool DataService::newWay(int x)\n{\n    return x > 0;\n}\n\n"
              "int DataService::readOnly() const\n{\n    return 1;\n}\n")
ROW_NEW = "| `newWay` | yes: checks the end | n/a – no lesson day | yes: own student | n/a – a new one | n/a – no text | `lessonKeepsItsDay` |\n"
ROW_THING = "| `Practice::addThing` | no – through the screen | n/a – no lesson day | no – through the screen | n/a – a new one | n/a – no text | `lessonKeepsItsDay` |\n"


def write_paths_repo(root, rows):
    make_repo(root)
    (root / "docs").mkdir()
    (root / "src/app/Practice.h").write_text(PRACTICE_H, encoding="utf-8")
    (root / "src/app/DataServicePractice.cpp").write_text(SCREEN_CPP, encoding="utf-8")
    (root / "src/app/Practice.cpp").write_text("bool Practice::addThing(int a) { return a > 0; }\n", encoding="utf-8")
    (root / "docs/tasks-model.md").write_text(
        "# Model\n\n## Write paths and their guards (review round 4)\n\n| Write path | Ended | First day | Foreign | Loaded "
        "| Private | Tests |\n|---|---|---|---|---|---|---|\n" + rows + "\n## Next\n", encoding="utf-8")
    return {"extra": ["check_write_paths"]}


@case("a write path without a row fails", "write path newWay has no row")
def _(root):
    return write_paths_repo(root, ROW_THING)


@case("a public model write path without a row fails", "write path Practice::addThing has no row")
def _(root):
    return write_paths_repo(root, ROW_NEW)


@case("a guard cell without a reason fails", "newWay / Ended")
def _(root):
    return write_paths_repo(root, ROW_NEW.replace("yes: checks the end", "no") + ROW_THING)


@case("a write path row without a test fails", "newWay: name a test or UI case")
def _(root):
    return write_paths_repo(root, ROW_NEW.replace("`lessonKeepsItsDay`", "geprüft") + ROW_THING)


@case("all write paths with their rows pass", "")
def _(root):
    return write_paths_repo(root, ROW_NEW + ROW_THING)


# ---------------------------------------------------------------- review round 5


@case("a test named only in a string fails", "`lessonOnlyInAString` is no test")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace("Nachweis: `lessonKeepsItsDay` in Commit", "Nachweis: `lessonOnlyInAString` in Commit"))


@case("a test of the student app is a test", "")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace("Nachweis: `lessonKeepsItsDay` in Commit", "Nachweis: `studentAnswersByRound` in Commit"))
    (root / "student" / "tests").mkdir(parents=True)
    (root / "student" / "tests" / "tst_student.cpp").write_text("void studentAnswersByRound() {}\n", encoding="utf-8")


@case("--strict without --base fails", "--strict needs --base")
def _(root):
    return {"argv": ["--strict"]}


@case("a report without the fresh agent's check fails", "no section '## Vorprüfung durch einen frischen Agenten'")
def _(root):
    make_repo(root, report=lambda c: good_report(c).split("## Vorprüfung durch einen frischen Agenten")[0])


@case("the fresh agent's section without a count fails", "say how many findings")
def _(root):
    make_repo(root, report=lambda c: good_report(c).replace("2 Befunde, beide repariert", "Alles angesehen, alles gut"))


# ---------------------------------------------------------------- file dialogs (round 12)

PICKER_QML = ("import Qupil\nItem {\n    AppFileDialog { id: picker; onChosen: (file) => use(file) }\n"
              "    AppFolderDialog {\n        id: folders\n    }\n    function go() { picker.pick() }\n}\n")


def picker_repo(root, qml, change=lambda name, text: text):
    make_repo(root)
    (root / "qml").mkdir()
    (root / "qml/Picker.qml").write_text(qml, encoding="utf-8")
    for name in ("AppFileDialog", "AppFolderDialog"):   # the real ones
        text = (HERE.parents[1] / "qml" / f"{name}.qml").read_text(encoding="utf-8")
        (root / "qml" / f"{name}.qml").write_text(change(name, text), encoding="utf-8")
    return {"extra": ["check_file_dialogs"]}


@case("a pick() that opens before it notes the data fails", "AppFileDialog.pick() must note the data first")
def _(root):
    return picker_repo(root, PICKER_QML, lambda n, t: t.replace("        noteAsked()\n        open()", "        open()\n        noteAsked()") if n == "AppFileDialog" else t)


@case("a folder pick() that notes nothing fails", "AppFolderDialog.pick() must note the data first")
def _(root):
    return picker_repo(root, PICKER_QML, lambda n, t: t.replace("        noteAsked()\n        open()", "        open()") if n == "AppFolderDialog" else t)


@case("a file handed on for any data fails", "AppFileDialog must hand on a file only for the data it was asked for")
def _(root):
    return picker_repo(root, PICKER_QML, lambda n, t: t.replace("askedFor === App.dataGeneration ? chosen(selectedFile) : dropped()", "chosen(selectedFile)"))


@case("a file dialog opened with pick() passes", "")
def _(root):
    return picker_repo(root, PICKER_QML)


@case("a file dialog opened with open() fails", "picker.open() takes no note of the data")
def _(root):
    return picker_repo(root, PICKER_QML.replace("picker.pick()", "picker.open()"))


@case("a folder dialog opened with open() fails", "folders.open() takes no note of the data")
def _(root):
    return picker_repo(root, PICKER_QML.replace("picker.pick()", "folders.open()"))


@case("a plain FileDialog fails", "FileDialog instead of AppFileDialog")
def _(root):
    return picker_repo(root, PICKER_QML.replace("AppFileDialog { id: picker", "FileDialog { id: picker"))


# ---------------------------------------------------------------- worker threads (round 13)

def worker_repo(root, name, code):
    make_repo(root)
    (root / "src/app").mkdir(parents=True, exist_ok=True)
    (root / "src/app" / name).write_text(code, encoding="utf-8")
    return {"extra": ["check_worker_threads"]}


@case("a worker through BackgroundWork passes", "")
def _(root):
    return worker_repo(root, "Thing.cpp", "void f() { inWorker<int>(app, this, [] { return 1; }, [](int) {}); }\n")


@case("an own worker thread fails", "QThread::create outside BackgroundWork.h")
def _(root):
    return worker_repo(root, "Thing.cpp", "void f() { auto *t = QThread::create([] {}); t->start(); }\n")


@case("a worker without the app fails", "inWorker without the app holds nothing")
def _(root):
    return worker_repo(root, "Thing.cpp", "void f() { inWorker<int>(nullptr, this, [] { return 1; }, [](int) {}); }\n")


@case("a second thread in an allowed file fails", "2 worker threads in src/app/AppController.cpp, 1 allowed")
def _(root):
    return worker_repo(root, "AppController.cpp", "void f() { QThread::create([] {}); }\nvoid g() { QThread::create([] {}); }\n")


@case("new QThread fails", "new QThread outside BackgroundWork.h")
def _(root):
    return worker_repo(root, "Thing.cpp", "void f() { auto *t = new QThread; t->start(); }\n")


@case("QtConcurrent fails", "QtConcurrent:: outside BackgroundWork.h")
def _(root):
    return worker_repo(root, "Thing.cpp", "void f() { QtConcurrent::run([] {}); }\n")


# ---------------------------------------------------------------- replace decisions (round 16)

SYNC_CPP = ("void SyncController::disconnectNextcloud()\n{\n    m_app->cancelReplace(AppController::ReplaceBy::Nextcloud);\n}\n"
            "void SyncController::fetchUserId(const QString &a)\n{\n    m_app->cancelReplace(AppController::ReplaceBy::Nextcloud);\n}\n"
            "void SyncController::resetAll()\n{\n    m_app->cancelReplace(AppController::ReplaceBy::Nextcloud);\n}\n"
            "void SyncController::setPassword(int m)\n{\n    m_app->cancelReplace(AppController::ReplaceBy::Wifi);\n    t = m_app->beginReplace(AppController::ReplaceBy::Nextcloud);\n    inWorker<R>(m_app, this, w, d);\n}\n")
WIFI_CPP = ("void WifiController::resolveJoin(const QString &p, int mode)\n{\n    m_app->cancelReplace(AppController::ReplaceBy::Wifi);\n    m_app->cancelReplace(AppController::ReplaceBy::Nextcloud);\n}\n"
            "void WifiController::forget(const QString &p)\n{\n    m_app->cancelReplace(AppController::ReplaceBy::Wifi);\n}\n"
            "void WifiController::setEnabled(bool on)\n{\n    m_app->cancelReplace(AppController::ReplaceBy::Wifi);\n}\n"
            "void WifiController::addPeer(const Peer &p)\n{\n    m_app->cancelReplace(AppController::ReplaceBy::Wifi);\n}\n"
            "void WifiController::resetAll()\n{\n    m_app->cancelReplace(AppController::ReplaceBy::Wifi);\n}\n"
            "void WifiController::replaceByPeer(int p)\n{\n    t = m_app->beginReplace(AppController::ReplaceBy::Wifi);\n    inWorker<R>(m_app, this, w, d);\n}\n")


def replace_repo(root, sync=SYNC_CPP, wifi=WIFI_CPP):
    make_repo(root)
    (root / "src/app").mkdir(parents=True, exist_ok=True)
    (root / "src/app/SyncController.cpp").write_text(sync, encoding="utf-8")
    (root / "src/app/WifiController.cpp").write_text(wifi, encoding="utf-8")
    return {"extra": ["check_replace_decisions"]}


@case("decisions that take back a running replace pass", "")
def _(root):
    return replace_repo(root)


@case("forgetting a device without cancelReplace fails", "WifiController::forget changes the decision without cancelReplace(")
def _(root):
    return replace_repo(root, wifi=WIFI_CPP.replace("p)\n{\n    m_app->cancelReplace(AppController::ReplaceBy::Wifi);", "p)\n{\n    removePeer();"))


@case("cancelReplace only in a comment fails", "SyncController::disconnectNextcloud changes the decision without cancelReplace(")
def _(root):
    return replace_repo(root, sync=SYNC_CPP.replace("{\n    m_app->cancelReplace(AppController::ReplaceBy::Nextcloud);\n}\nvoid SyncController::fetchUserId",
                                                    "{\n    // m_app->cancelReplace(AppController::ReplaceBy::Nextcloud);\n}\nvoid SyncController::fetchUserId"))


@case("cancelReplace only in a string fails", "SyncController::resetAll changes the decision without cancelReplace(")
def _(root):
    return replace_repo(root, sync=SYNC_CPP.replace("resetAll()\n{\n    m_app->cancelReplace(AppController::ReplaceBy::Nextcloud);", "resetAll()\n{\n    log(\"cancelReplace()\");"))


@case("deciding over Wi-Fi leaves a Nextcloud replace running fails", "WifiController::resolveJoin leaves the other way's replace running")
def _(root):
    return replace_repo(root, wifi=WIFI_CPP.replace("    m_app->cancelReplace(AppController::ReplaceBy::Nextcloud);\n", ""))


@case("deciding about the Nextcloud leaves a Wi-Fi replace running fails", "SyncController::setPassword leaves the other way's replace running")
def _(root):
    return replace_repo(root, sync=SYNC_CPP.replace("    m_app->cancelReplace(AppController::ReplaceBy::Wifi);\n", ""))


@case("the other way taken back only sometimes fails", "WifiController::resolveJoin leaves the other way's replace running")
def _(root):
    return replace_repo(root, wifi=WIFI_CPP.replace("    m_app->cancelReplace(AppController::ReplaceBy::Nextcloud);\n", "    if (mode)\n        m_app->cancelReplace(AppController::ReplaceBy::Nextcloud);\n"))


@case("the other way taken back after a return fails", "SyncController::setPassword leaves the other way's replace running")
def _(root):
    return replace_repo(root, sync=SYNC_CPP.replace("    m_app->cancelReplace(AppController::ReplaceBy::Wifi);\n", "    if (m == 2)\n        return;\n    m_app->cancelReplace(AppController::ReplaceBy::Wifi);\n"))


@case("the other way taken back after the loading began fails", "SyncController::setPassword leaves the other way's replace running")
def _(root):
    return replace_repo(root, sync=SYNC_CPP.replace("    m_app->cancelReplace(AppController::ReplaceBy::Wifi);\n", "").replace("    inWorker<R>(m_app, this, w, d);\n", "    inWorker<R>(m_app, this, w, d);\n    m_app->cancelReplace(AppController::ReplaceBy::Wifi);\n"))


@case("a ticket of the other way of syncing fails", "WifiController::replaceByPeer takes no ticket (beginReplace) before it loads")
def _(root):
    return replace_repo(root, wifi=WIFI_CPP.replace("beginReplace(AppController::ReplaceBy::Wifi)", "beginReplace(AppController::ReplaceBy::Nextcloud)"))


@case("a decision taken back only sometimes fails", "WifiController::forget changes the decision without cancelReplace(")
def _(root):
    return replace_repo(root, wifi=WIFI_CPP.replace("forget(const QString &p)\n{\n    m_app", "forget(const QString &p)\n{\n    if (p == m_last)\n        m_app"))


@case("a ticket taken after the loading began fails", "WifiController::replaceByPeer takes no ticket (beginReplace) before it loads")
def _(root):
    return replace_repo(root, wifi=WIFI_CPP.replace("    t = m_app->beginReplace(AppController::ReplaceBy::Wifi);\n    inWorker<R>(m_app, this, w, d);\n",
                                                    "    inWorker<R>(m_app, this, w, d);\n    t = m_app->beginReplace(AppController::ReplaceBy::Wifi);\n"))


@case("loading to replace without holding the data fails", "SyncController::setPassword takes no ticket (beginReplace) before it loads in inWorker")
def _(root):
    return replace_repo(root, sync=SYNC_CPP.replace("inWorker<R>", "inWorkerForData<R>"))


@case("a return before cancelReplace fails", "WifiController::forget can return before cancelReplace()")
def _(root):
    return replace_repo(root, wifi=WIFI_CPP.replace("forget(const QString &p)\n{\n", "forget(const QString &p)\n{\n    if (p.isEmpty())\n        return;\n"))


@case("the known first line of setEnabled may return", "")
def _(root):
    return replace_repo(root, wifi=WIFI_CPP.replace("setEnabled(bool on)\n{\n", "setEnabled(bool on)\n{\n    if (on == m_enabled)\n        return;\n"))


@case("cancelReplace of the other way of syncing fails", "WifiController::forget changes the decision without cancelReplace(")
def _(root):
    return replace_repo(root, wifi=WIFI_CPP.replace("forget(const QString &p)\n{\n    m_app->cancelReplace(AppController::ReplaceBy::Wifi)",
                                                    "forget(const QString &p)\n{\n    m_app->cancelReplace(AppController::ReplaceBy::Nextcloud)"))


@case("switching Wi-Fi off without cancelReplace fails", "WifiController::setEnabled changes the decision without cancelReplace(")
def _(root):
    return replace_repo(root, wifi=WIFI_CPP.replace("setEnabled(bool on)\n{\n    m_app->cancelReplace(AppController::ReplaceBy::Wifi);", "setEnabled(bool on)\n{\n    stop();"))


@case("a decision function defined twice fails", "WifiController::forget is defined more than once")
def _(root):
    return replace_repo(root, wifi=WIFI_CPP + "void WifiController::forget(int row)\n{\n    m_app->cancelReplace(AppController::ReplaceBy::Wifi);\n}\n")


@case("a missing decision function fails", "WifiController::resolveJoin not found")
def _(root):
    return replace_repo(root, wifi=WIFI_CPP.replace("resolveJoin", "decideJoin"))


# ---------------------------------------------------------------- the gate (19.12.2026)

GATED_CPP = ("bool DataService::updateNote(const QString &id, const QString &loaded)\n{\n"
             "    Qupil::Store::Transaction write(m_store);\n"
             "    if (!gateAllows(u\"note\"_s, id, false, loaded))\n        return false;\n"
             "    return m_store->update(u\"note\"_s, id, {});\n}\n\n"
             "QString DataService::addNote(const QString &m)\n{\n    return m_store->create(u\"note\"_s, {});\n}\n")
UNGATED = ("bool DataService::renameNote(const QString &id)\n{\n"
           "    // gateAllows( only in a comment counts for nothing\n"
           "    return m_store->update(u\"note\"_s, id, {});\n}\n")


def gate_repo(root, cpp, qml=""):
    make_repo(root)
    (root / "src/app/DataService.cpp").write_text(cpp, encoding="utf-8")
    if qml:
        (root / "qml").mkdir()
        (root / "qml/Editor.qml").write_text(qml, encoding="utf-8")
    return {"extra": ["check_gate"]}


@case("a note write without the gate fails", "renameNote writes a note or plan without the gate")
def _(root):
    return gate_repo(root, GATED_CPP + UNGATED)


@case("a gate whose answer is dropped fails", "renameNote writes a note or plan without the gate")
def _(root):
    return gate_repo(root, GATED_CPP + UNGATED.replace("    // gateAllows( only in a comment counts for nothing\n",
                                                       "    gateAllows(u\"note\"_s, id, false, id);\n"))


@case("a gate asked before the transaction fails", "updateNote asks the gate outside the transaction")
def _(root):
    begin = "    Qupil::Store::Transaction write(m_store);\n"
    return gate_repo(root, GATED_CPP.replace(begin, "").replace("    return m_store->update(", begin + "    return m_store->update(", 1))


@case("a transaction only in a comment fails", "updateNote asks the gate outside the transaction")
def _(root):
    return gate_repo(root, GATED_CPP.replace("    Qupil::Store::Transaction write", "    // Qupil::Store::Transaction write"))


@case("a gate asked after the write fails", "renameNote writes a note or plan without the gate")
def _(root):
    return gate_repo(root, GATED_CPP + UNGATED.replace(
        "    return m_store->update(u\"note\"_s, id, {});\n}",
        "    m_store->update(u\"note\"_s, id, {});\n    if (!gateAllows(u\"note\"_s, id, false, id))\n        return false;\n    return true;\n}"))


@case("a gate with an empty if fails", "renameNote writes a note or plan without the gate")
def _(root):
    return gate_repo(root, GATED_CPP + UNGATED.replace("    // gateAllows( only in a comment counts for nothing\n",
                                                       "    if (!gateAllows(u\"note\"_s, id, false, id, false)) {\n    }\n"))


@case("a gate only in a string fails", "renameNote writes a note or plan without the gate")
def _(root):
    return gate_repo(root, GATED_CPP + UNGATED.replace("    // gateAllows( only in a comment counts for nothing\n",
                                                       "    const char *t = \"if (!gateAllows(u, id, false, id, false)) return false;\";\n"))


@case("a gate that lets the caller say 'saved' fails", "renameNote writes a note or plan without the gate")
def _(root):
    return gate_repo(root, GATED_CPP + UNGATED.replace("    // gateAllows( only in a comment counts for nothing\n",
                                                       "    if (!gateAllows(u\"note\"_s, id, false, id, false))\n        return true;\n"))


@case("the text read now as the loaded one fails", "updateNote gives the gate 'm_store->get")
def _(root):
    return gate_repo(root, GATED_CPP.replace("gateAllows(u\"note\"_s, id, false, loaded)",
                                             "gateAllows(u\"note\"_s, id, false, m_store->get(u\"note\"_s, id).value(u\"content\"_s).toString())"))


@case("a QML call with the text read now fails", "Data.updateNote gets the text read now")
def _(root):
    return gate_repo(root, GATED_CPP, 'Item { onAccepted: Data.updateNote(id, day, text, all, Data.get("note", id).content, false) }\n')


WRAPPER = ("bool DataService::finishPlan(const QString &id, const QString &loaded)\n{\n"
           "    if (!gateAllows(u\"plan\"_s, id, false, loaded, false))\n        return false;\n"
           "    return m_store->update(u\"plan\"_s, id, {});\n}\n\n"
           "bool DataService::planToTasks(const QString &id, const QString &loaded)\n{\n"
           "    m_store->beginBatch();\n    return finishPlan(id, loaded);\n}\n")


@case("a function writing through a gated one without the gate fails", "planToTasks writes a note or plan through finishPlan without the gate")
def _(root):
    return gate_repo(root, GATED_CPP + WRAPPER)


@case("a function writing through a gated one with the text read now fails", "planToTasks gives the gate 'm_store->get")
def _(root):
    return gate_repo(root, GATED_CPP + WRAPPER.replace(
        "    m_store->beginBatch();\n    return finishPlan(id, loaded);",
        "    if (!gateAllows(u\"plan\"_s, id, false, m_store->get(u\"plan\"_s, id).value(u\"content\"_s).toString(), false))\n"
        "        return false;\n    return finishPlan(id, loaded);"))


@case("writing through this->finishPlan without the gate fails", "planToTasks writes a note or plan through finishPlan without the gate")
def _(root):
    return gate_repo(root, GATED_CPP + WRAPPER.replace("return finishPlan(", "return this->finishPlan("))


@case("writing through DataService::finishPlan without the gate fails", "planToTasks writes a note or plan through finishPlan without the gate")
def _(root):
    return gate_repo(root, GATED_CPP + WRAPPER.replace("return finishPlan(", "return DataService::finishPlan("))


@case("a gate with a row read in the function fails", "planToTasks gives the gate 'plan.value")
def _(root):
    return gate_repo(root, GATED_CPP + WRAPPER.replace(
        "    m_store->beginBatch();\n    return finishPlan(id, loaded);",
        "    const QVariantMap plan = m_store->get(u\"plan\"_s, id);\n"
        "    if (!gateAllows(u\"plan\"_s, id, false, plan.value(u\"content\"_s).toString(), false))\n"
        "        return false;\n    return finishPlan(id, loaded);"))


@case("the general writer on a note in QML fails", "Data.update(\"note\", …) passes by the gate")
def _(root):
    return gate_repo(root, GATED_CPP, 'Item { onAccepted: Data.update("note", id, { content: t }) }\n')


@case("gated writes and the listed exceptions pass", "")
def _(root):
    return gate_repo(root, GATED_CPP, 'Item { onAccepted: Data.updateNote(id, day, text, all, loaded, wasPrivate) }\n')


@case("a QML call without the loaded text fails", "Data.updateNote with 4 arguments, needs 6")
def _(root):
    return gate_repo(root, GATED_CPP, 'Item { onAccepted: Data.updateNote(id, day, f(a, "x, y"), all) }\n')


# ---------------------------------------------------------------- one step (review round 14)

STEP_CPP = ("bool DataService::finishAll(const QString &id)\n{\n"
            "    Qupil::Store::Transaction write(m_store);\n"
            "    const QVariantMap t = m_store->get(u\"task\"_s, id);\n"
            "    return !t.isEmpty() && write.end(m_store->update(u\"task\"_s, id, {}));\n}\n\n"
            "bool DataService::rename(const QString &id)\n{\n    return m_store->update(u\"task\"_s, id, {});\n}\n\n"
            "QVariantMap DataService::taskOf(const QString &id) const\n{\n    return m_store->get(u\"task\"_s, id);\n}\n")
BEGIN = "    Qupil::Store::Transaction write(m_store);\n"


def step_repo(root, cpp):
    make_repo(root)
    (root / "src/app/DataService.cpp").write_text(cpp, encoding="utf-8")
    exempt = {"archiveHtml": 0, "convertLegacyArchives": 0, "convertNext": 0, "archiveEntry": 0}
    (root / "src/app/DocumentService.cpp").write_text(
        "".join(f"void DocumentService::{n}()\n{{\n}}\n\n" for n in exempt), encoding="utf-8")
    return {"extra": ["check_one_step"]}


@case("reading and writing in one transaction, one write alone and reading alone pass", "")
def _(root):
    return step_repo(root, STEP_CPP)


@case("reading and writing without a transaction fails", "finishAll reads and writes without one transaction")
def _(root):
    return step_repo(root, STEP_CPP.replace(BEGIN, ""))


@case("a transaction after the read fails", "finishAll reads and writes without one transaction")
def _(root):
    read = "    const QVariantMap t = m_store->get(u\"task\"_s, id);\n"
    return step_repo(root, STEP_CPP.replace(BEGIN + read, read + BEGIN))


@case("a transaction only in a comment does not count for a step", "finishAll reads and writes without one transaction")
def _(root):
    return step_repo(root, STEP_CPP.replace(BEGIN, "    //" + BEGIN))


@case("reading and writing through other functions fails", "both reads and writes without one transaction")
def _(root):
    return step_repo(root, STEP_CPP + "\nbool DataService::both(const QString &id)\n{\n"
                                      "    return !taskOf(id).isEmpty() && rename(id);\n}\n")


@case("two writes without a transaction fail", "twice reads and writes without one transaction")
def _(root):
    return step_repo(root, STEP_CPP + "\nbool DataService::twice(const QString &id)\n{\n"
                                      "    return rename(id) && rename(id);\n}\n")


@case("the old batch in a service fails", "twice uses beginBatch()")
def _(root):
    return step_repo(root, STEP_CPP + "\nbool DataService::twice(const QString &id)\n{\n    m_store->beginBatch();\n"
                                      "    return m_store->endBatch(rename(id) && rename(id));\n}\n")


@case("an exception that does not exist any more fails", "convertNext in ONE_STEP_NOT_NEEDED does not exist")
def _(root):
    options = step_repo(root, STEP_CPP)
    p = root / "src/app/DocumentService.cpp"
    p.write_text(p.read_text(encoding="utf-8").replace("convertNext", "convertOne"), encoding="utf-8")
    return options


# ---------------------------------------------------------------- forms (OP-108, OP-110)

FORM = ("Sheet {\n    property var draft: ({})\n    property var loaded: ({})\n    function edit(id) {\n        loaded = fields()\n    }\n"
        "    onAccepted: {\n"
        "        if (!Data.updateStudent(id, Data.changedFields(loaded, fields)))\n            notSaved()\n    }\n}\n")


def form_repo(root, qml):
    make_repo(root)
    (root / "qml").mkdir(exist_ok=True)
    (root / "qml/Form.qml").write_text(qml, encoding="utf-8")
    return {"extra": ["check_forms"]}


@case("a form that saves what was changed and looks at the answer passes", "")
def _(root):
    return form_repo(root, FORM)


@case("a form that saves with the sheet passes", "")
def _(root):
    return form_repo(root, FORM.replace("if (!Data.updateStudent(id, Data.changedFields(loaded, fields)))\n            notSaved()", "saveForm(editor, \"event\", id)"))


@case("a form that writes past the sheet fails", "saveForm(editor, …) of Sheet.qml")
def _(root):
    return form_repo(root, FORM.replace("Data.updateStudent(id, ", "Data.update(\"event\", id, "))


@case("a form saved with the sheet needs what it would have sent", "loaded is not what the form would have sent")
def _(root):
    return form_repo(root, FORM.replace("if (!Data.updateStudent(id, Data.changedFields(loaded, fields)))\n            notSaved()", "saveForm(editor, \"event\", id)")
                               .replace("loaded = fields()", "loaded = draft"))


@case("a form that sends its whole draft fails", "sends the whole draft")
def _(root):
    return form_repo(root, FORM.replace("Data.changedFields(loaded, fields)", "fields"))


@case("a form that compares with the record instead of what it would send fails", "loaded is not what the form")
def _(root):
    return form_repo(root, FORM.replace("loaded = fields()", "loaded = draft"))


@case("a form that does not look at the answer fails", "is not looked at")
def _(root):
    return form_repo(root, FORM.replace("if (!Data.update", "Data.update").replace("fields)))\n            notSaved()", "fields))"))


@case("one field set outside a form is no form", "")
def _(root):
    return form_repo(root, "Menu {\n    onTriggered: Data.updatePiece(id, { state: 1 }, true)\n}\n")


def main():
    failed = 0
    for name, expect, build in CASES:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            options = build(root) or {}
            if "argv" in options:   # the checker's own command line
                r = subprocess.run([sys.executable, "-I", str(HERE / "check-rules.py"), *options["argv"]],
                                   capture_output=True, text=True)
                problems = [r.stdout + r.stderr] if r.returncode else []
            else:
                problems = run(options.get("root", root), options.get("base"), options.get("strict", False),
                               options.get("skip_commits", False), options.get("extra", ()))
            ok = (not problems) if expect == "" else any(expect in p for p in problems)
            if not ok:
                failed += 1
                print(f"FAIL {name}: expected {'no problem' if expect == '' else repr(expect)}, got {problems}")
            else:
                print(f"ok   {name}")
    print(f"check-rules counter-tests: {len(CASES) - failed} of {len(CASES)} as expected")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
