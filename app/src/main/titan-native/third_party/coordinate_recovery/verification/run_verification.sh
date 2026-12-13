#!/bin/sh
# Run from any directory. The input file is only read by the emulators.
set -eu
if [ "$#" -lt 1 ]; then
  echo "Usage: $0 /path/to/original.elf [python-with-unicorn-and-pyelftools]" >&2
  exit 2
fi
sample=$1
python=${2:-python3}
package=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
build=$(mktemp -d "${TMPDIR:-/tmp}/coordinate-verification.XXXXXX")
trap 'rm -rf "$build"' EXIT HUP INT TERM
for kind in filter reader projection; do
  "${CXX:-c++}" -std=c++17 -O2 -fno-fast-math -ffp-contract=off \
    "$package/verification/${kind}_runner.cpp" -o "$build/${kind}_runner"
  PYTHONDONTWRITEBYTECODE=1 "$python" "$package/verification/verify_${kind}.py" \
    "$sample" --runner "$build/${kind}_runner"
done
"${CXX:-c++}" -std=c++17 -O2 -fno-fast-math -ffp-contract=off \
  "$package/verification/pipeline_test.cpp" -o "$build/pipeline_test"
"$build/pipeline_test"
