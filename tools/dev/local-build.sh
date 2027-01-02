#!/bin/bash
# The local build with Qt 6.8 (see qt68.sh): copies the working tree to $QUPIL_WORK/qt68/src-tree, as it is,
# and builds it in $QUPIL_WORK/qt68/build. Exits with the build's exit code. --copy: only the copy.
S=${QUPIL_WORK:-/home/claude/work}
T=$S/qt68
HERE="$(cd "$(dirname "$0")" && pwd)"
# One at a time: builds, tests and sabotage runs share the copy and its build folder
[ -n "${QUPIL_LOCKED:-}" ] || { mkdir -p "$S/qt68"; exec 9> "$S/qt68/lock"; flock -n 9 || { echo "another build or test run is going on in $S/qt68"; exit 1; }; export QUPIL_LOCKED=1; }
set -e
mkdir -p "$T/src-tree" "$T/new-tree"
cd "$(git -C "$HERE" rev-parse --show-toplevel)"
# Only what changed is written, so only that is built again
rm -rf "$T/new-tree" && mkdir -p "$T/new-tree"
{ git ls-files -z; git ls-files -o --exclude-standard -z; } | while IFS= read -r -d '' f; do [ -f "$f" ] && printf '%s\0' "$f"; done \
    | xargs -0 cp --parents -t "$T/new-tree"
rsync -rlc --perms --delete "$T/new-tree/" "$T/src-tree/"
rm -rf "$T/new-tree"
set +e
cd "$T"
[ "${1:-}" = --copy ] && exit 0
# (with the tests, also in a build folder that was set up without them)
if [ ! -f build/build.ninja ] || ! grep -q '^QUPIL_BUILD_TESTS:BOOL=ON$' build/CMakeCache.txt; then
    "$HERE/qt68.sh" cmake -S "$T/src-tree" -B "$T/build" -G Ninja -DCMAKE_BUILD_TYPE=Debug -DQUPIL_BUILD_TESTS=ON > cfg.log 2>&1 || { tail -30 cfg.log; exit 1; }
fi
"$HERE/qt68.sh" cmake --build "$T/build" > build.log 2>&1
rc=$?
grep -E "error|warning:|FAILED|undefined" build.log | head -40
echo "build exit $rc"; exit $rc
