#!/bin/bash
# The student app (student/) locally in one go: builds it with Qt 6.8 (qt68.sh)
# and runs its three tests without a screen. Prints only what
# failed. Takes about two minutes.
#
#   tools/dev/student-test.sh [--no-build] [test function …]
#
#   tools/dev/student-test.sh                                  # build, all three tests
#   tools/dev/student-test.sh uiKeepsClearOfTheSystemBars      # build, one case of tst_studentapp
#
# Build tree: $QUPIL_WORK/qt68/student-build, logs in $QUPIL_WORK. The exit code is the tests'; a failed
# build exits with 1 before any test runs – an old binary passing the tests must never look like
# a check of the new code. What only a device shows (keyboard, links, scanner, the screen's
# edges) runs on GitHub: the emulator and simulator jobs of the workflow "Student app" on every
# push; see tools/dev/ci-status.sh and docs/student-app.md.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
S=${QUPIL_WORK:-/home/claude/work}
# One at a time: builds, tests and sabotage runs share the copy and its build folder
[ -n "${QUPIL_LOCKED:-}" ] || { mkdir -p "$S/qt68"; exec 9> "$S/qt68/lock"; flock -n 9 || { echo "another build or test run is going on in $S/qt68"; exit 1; }; export QUPIL_LOCKED=1; }
B=$S/qt68/student-build
build=1
[ "${1:-}" = "--no-build" ] && { build=0; shift; }
mkdir -p "$S"

if [ $build = 1 ]; then
    if ! { "$HERE/local-build.sh" --copy && "$HERE/qt68.sh" cmake -S "$S/qt68/src-tree/student" -B "$B" -G Ninja && "$HERE/qt68.sh" cmake --build "$B"; } > "$S/student-build.log" 2>&1; then
        grep -E "error|Error|FAILED" "$S/student-build.log" | head -20
        echo "BUILD FAILED – no test run ($S/student-build.log)"
        exit 1
    fi
    echo "build exit 0"
fi

failed=0
run() {     # run <test> [functions …]
    local t=$1 rc; shift
    [ -x "$B/$t" ] || { echo "$t: not built"; failed=1; return; }
    # (a program is stopped after 300 s as a whole, not per function: all of tst_studentapp takes as long)
    ( cd "$B" && QTEST_FUNCTION_TIMEOUT=1500000 QT_QPA_PLATFORM=offscreen "$HERE/qt68.sh" timeout "${QUPIL_TEST_TIMEOUT:-1500}" "./$t" "$@" ) > "$S/$t.log" 2>&1
    rc=$?
    echo "$t: rc=$rc, $(grep -E '^Totals' "$S/$t.log" || echo 'no totals') ($S/$t.log)"
    grep -E -A6 '^(FAIL!|XPASS)' "$S/$t.log" | cut -c1-300 | head -40
    [ $rc -eq 0 ] || failed=1
}

if [ $# -gt 0 ]; then
    run tst_studentapp "$@"             # single cases are those of the app's own test
else
    run tst_booklet
    run tst_teacherside
    run tst_studentapp
fi
exit $failed
