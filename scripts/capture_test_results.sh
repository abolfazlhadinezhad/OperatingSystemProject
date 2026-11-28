#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"; mkdir -p "$root/docs/evidence"
{
  echo '$ cmake --build build --parallel'; cmake --build "$root/build" --parallel
  echo '$ ctest --test-dir build --output-on-failure'; ctest --test-dir "$root/build" --output-on-failure
} 2>&1 | tee "$root/docs/evidence/build-and-tests.txt"
