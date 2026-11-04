#!/bin/bash
set -uo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
INVALID_DIR="$SCRIPT_DIR/invalid"
COMPILER="$ROOT_DIR/mccomp"

cd "$ROOT_DIR" || exit 1

echo "Building compiler..."
if ! make mccomp; then
  echo "Compiler build failed"
  exit 1
fi

failed=0
passed=0
count=0

while IFS= read -r -d '' source; do
  count=$((count + 1))
  output="$(mktemp)"

  if "$COMPILER" "$source" >"$output" 2>&1; then
    echo "FAIL: accepted invalid program: ${source##*/}"
    cat "$output"
    failed=$((failed + 1))
  else
    echo "PASS: rejected ${source##*/}"
    passed=$((passed + 1))
  fi

  rm -f "$output"
done < <(find "$INVALID_DIR" -maxdepth 1 -type f -name '*.c' -print0 | sort -z)

echo
echo "Invalid-program tests: $passed/$count rejected"

if [ "$failed" -ne 0 ]; then
  echo "$failed invalid program(s) were accepted"
  exit 1
fi

echo "All invalid programs were rejected"
