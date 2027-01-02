#!/bin/bash
# Local UI test in one go: builds with Qt 6.8 (and stops if the build fails), runs the given
# UI test cases without a screen and prints only what matters.
#
#   tools/dev/local-test.sh [--no-build] <case,case,…> [WxH] [name]
#
# Results: $QUPIL_WORK/tr/<name>/s (results.md, fail-<case>.png/.txt), log in …/<name>/log.
# The exit code is the test's; a failed build exits with 1 before any test runs – an old binary
# passing the tests must never look like a check of the new code.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
S=${QUPIL_WORK:-/home/claude/work}
# One at a time: builds, tests and sabotage runs share the copy and its build folder
[ -n "${QUPIL_LOCKED:-}" ] || { mkdir -p "$S/qt68"; exec 9> "$S/qt68/lock"; flock -n 9 || { echo "another build or test run is going on in $S/qt68"; exit 1; }; export QUPIL_LOCKED=1; }
build=1
[ "${1:-}" = "--no-build" ] && { build=0; shift; }
cases=${1:?usage: local-test.sh [--no-build] <cases> [WxH] [name]}
size=${2:-390x844}
name=${3:-run}

if [ $build = 1 ]; then
    "$HERE/local-build.sh" || { echo "BUILD FAILED – no test run"; exit 1; }
fi

out=$S/tr/$name
rm -rf "$out"; mkdir -p "$out/d" "$out/s"
QT_QPA_PLATFORM=offscreen QT_MESSAGE_PATTERN='%{message}' "$HERE/qt68.sh" timeout "${QUPIL_TEST_TIMEOUT:-900}" \
    "$S/qt68/build/qupil" --ui-test "$out/s" --lang de --ui-test-size "$size" \
    --data-dir "$out/d" --ui-test-phase "only:$cases" > "$out/log" 2>&1
rc=$?                               # (a crash, 139, is an error like any other: none is run again)
if [ $rc -ne 0 ] && [ "$name" != sabotage ]; then   # not to be guessed at later
    keep=$S/crashes/$(date +%Y%m%d-%H%M%S)-$name-failed
    mkdir -p "$keep"
    cp -r "$out/log" "$out/s/." "$keep/"
fi
echo "rc=$rc ($out)"
grep -E "qml|QML|Error|FAILED|cases passed|unreadable|Binding" "$out/log" \
    | grep -v 'stale\|StandardPaths\|Cyclic' | head -"${QUPIL_TEST_LINES:-10}"
grep -B2 -A8 "❌" "$out/s/results.md" 2>/dev/null | cut -c1-400 | head -24
exit $rc
