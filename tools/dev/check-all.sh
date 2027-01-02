#!/bin/bash
# The local check loop before calling a change done (Leitlinien, "Arbeitsweise", Regel 5):
# rules → build (Qt 6.8, see qt68.sh) → all non-UI tests → optional UI cases.
#
#   tools/dev/check-all.sh [ui-cases] [base-ref]
#
#   ui-cases   comma list for local-test.sh in phone and wide size, e.g. practice-tasks,note-save
#   base-ref   for the warning "data core changed without test" (default origin/main)
#
# The complete UI tests, and those on real screens, run in CI.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
S=${QUPIL_WORK:-/home/claude/work}
# One at a time: builds, tests and sabotage runs share the copy and its build folder
[ -n "${QUPIL_LOCKED:-}" ] || { mkdir -p "$S/qt68"; exec 9> "$S/qt68/lock"; flock -n 9 || { echo "another build or test run is going on in $S/qt68"; exit 1; }; export QUPIL_LOCKED=1; }
cases=${1:-}
base=${2:-origin/main}

echo "== rules"
python3 -I "$HERE/test_check_rules.py" > "$S/check-rules-selftest.log" || { cat "$S/check-rules-selftest.log"; exit 1; }
python3 -I "$HERE/test_sabotage.py" > "$S/sabotage-selftest.log" || { cat "$S/sabotage-selftest.log"; exit 1; }
python3 -I "$HERE/check-rules.py" --base "$base" --strict || exit 1

echo "== build"
"$HERE/local-build.sh" > "$S/check-all-build.log" 2>&1 || { tail -20 "$S/check-all-build.log"; echo "BUILD FAILED"; exit 1; }

echo "== tests (without UI)"
QT_QPA_PLATFORM=offscreen "$HERE/qt68.sh" ctest --test-dir "$S/qt68/build" -E '^ui_test' --no-tests=error --output-on-failure || exit 1

if [ -n "$cases" ]; then
    for size in 390x844 1280x800; do
        echo "== UI $cases $size"
        "$HERE/local-test.sh" --no-build "$cases" "$size" "check-${size}" || exit 1
    done
fi
echo "== all checks passed (Linux with Qt 6.8; the devices are tested in CI)"
