#!/bin/bash
# The local check loop before calling a change done (Leitlinien, "Arbeitsweise", Regel 5):
# rules → build (Qt 6.4, see qt64build.sh) → all non-UI tests → optional UI cases.
#
#   tools/dev/check-all.sh [ui-cases] [base-ref]
#
#   ui-cases   comma list for local-test.sh in phone and wide size, e.g. practice-tasks,note-save
#   base-ref   for the warning "data core changed without test" (default origin/main)
#
# The complete UI tests run in CI: Qt 6.4 crashes at random without a screen here.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
S=${QUPIL_WORK:-/home/claude/work}
cases=${1:-}
base=${2:-origin/main}

echo "== rules"
python3 -I "$HERE/test_check_rules.py" > "$S/check-rules-selftest.log" || { cat "$S/check-rules-selftest.log"; exit 1; }
python3 -I "$HERE/test_sabotage.py" > "$S/sabotage-selftest.log" || { cat "$S/sabotage-selftest.log"; exit 1; }
python3 -I "$HERE/check-rules.py" --base "$base" --strict || exit 1

echo "== build"
"$HERE/qt64build.sh" > "$S/check-all-build.log" 2>&1 || { tail -20 "$S/check-all-build.log"; echo "BUILD FAILED"; exit 1; }

echo "== tests (without UI)"
QT_QPA_PLATFORM=offscreen ctest --test-dir "$S/qt64test/build" -E '^ui_test' --output-on-failure || exit 1

if [ -n "$cases" ]; then
    for size in 390x844 1280x800; do
        echo "== UI $cases $size"
        "$HERE/local-test.sh" --no-build "$cases" "$size" "check-${size}" || exit 1
    done
fi
echo "== all checks passed (local Qt 6.4: a first check; CI and the devices use Qt 6.8)"
