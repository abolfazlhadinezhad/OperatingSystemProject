#!/usr/bin/env bash
set -euo pipefail
python3 tests/stress.py --build-dir build "$@"
