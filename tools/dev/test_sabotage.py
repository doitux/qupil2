#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Qupil contributors
# SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
"""Counter-tests of tools/dev/sabotage.py (review round 4): what must not count as caught.

    python3 -I tools/dev/test_sabotage.py      # exit 1 when the tool counts a wrong failure
"""
import importlib.util
import sys
from pathlib import Path

spec = importlib.util.spec_from_file_location("sabotage", Path(__file__).resolve().parent / "sabotage.py")
sabotage = importlib.util.module_from_spec(spec)
spec.loader.exec_module(sabotage)

RESULTS = """| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders | 10.4 s |  |
| {mark} | practice-lesson-flow – test mode, phase 3 | 61.7 s | {failure} |
"""

CASES = [
    ("a UI case failing at the step it guards is caught", "caught at",
     lambda: sabotage.ui_result(RESULTS.format(mark="❌", failure="step 156: before the start is refused too"),
                                "practice-lesson-flow", "before the start is refused")),
    ("a UI case failing at another step is not caught", "WRONG STEP",
     lambda: sabotage.ui_result(RESULTS.format(mark="❌", failure='step 11: see "^Aufgaben verwenden$"'),
                                "practice-lesson-flow", "before the start is refused")),
    ("a UI case that passes is not caught", "NOT CAUGHT",
     lambda: sabotage.ui_result(RESULTS.format(mark="✅", failure=""), "practice-lesson-flow", "before the start")),
    ("a UI case without a named step is not caught", "NO STEP NAMED",
     lambda: sabotage.ui_result(RESULTS.format(mark="❌", failure="step 3: x"), "practice-lesson-flow", "")),
    ("a UI case that did not run is not caught", "NOT CAUGHT",
     lambda: sabotage.ui_result("", "practice-lesson-flow", "x")),
    ("a unit test failing at the expected assertion is caught", "caught",
     lambda: sabotage.unit_result("PASS   : T::a()\nFAIL!  : T::b() 'x' returned FALSE.\n", "'x'")),
    ("a unit case without an expected failure is not counted", "NO EXPECT NAMED",
     lambda: sabotage.unit_result("FAIL!  : T::b() 'x' returned FALSE.\n")),
    ("an expected value in the Actual line counts", "caught",
     lambda: sabotage.unit_result("FAIL!  : T::b() Compared values are not the same\n   Actual   (task(t).value(u\"state\"_s).toInt()): 0\n"
                                  "   Expected (int(Practice::Paused)): 1\n   Loc: [x.cpp(12)]\n", "Practice::Paused")),
    ("the same test failing at another QCOMPARE is not caught", "WRONG FAILURE",
     lambda: sabotage.unit_result("FAIL!  : T::b() Compared values are not the same\n   Actual   (title): \"A\"\n   Expected (u\"B\"_s): \"B\"\n",
                                  "Practice::Paused")),
    ("a unit test failing for another reason than expected is not caught", "WRONG FAILURE",
     lambda: sabotage.unit_result("FAIL!  : T::b() 'y' returned FALSE.\n", "'x'")),
    ("a unit test that passes is not caught", "NOT CAUGHT",
     lambda: sabotage.unit_result("PASS   : T::b()\nTotals: 1 passed\n")),
    ("a name that is no case is told", "['tpyo']",
     lambda: str(sabotage.chosen([{"name": "a", "unit": {}}], ["a", "tpyo"], None)[1])),
    ("only the named cases are run", "1",
     lambda: str(len(sabotage.chosen([{"name": "a", "unit": {}}, {"name": "b", "ui": {}}], ["b"], None)[0]))),
    ("a test that is red already proves nothing", "RED BEFORE",
     lambda: sabotage.red_before("FAIL!  : T::b() 'x' returned FALSE.\nTotals: 2 passed, 1 failed, 0 skipped\n")),
    ("a test that did not run proves nothing", "DID NOT RUN",
     lambda: sabotage.red_before("")),
    ("a test that passes may be used", "usable",
     lambda: sabotage.red_before("PASS   : T::b()\nTotals: 3 passed, 0 failed, 0 skipped, 0 blacklisted, 2ms\n") or "usable"),
]


def main():
    failed = 0
    for name, expect, run in CASES:
        got = run()
        ok = got.startswith(expect)
        failed += not ok
        print(f"{'ok  ' if ok else 'FAIL'} {name}: {got[:80]}")
    print(f"sabotage counter-tests: {len(CASES) - failed} of {len(CASES)} as expected")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
