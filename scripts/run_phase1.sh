#!/usr/bin/env bash
set -euo pipefail
"$(dirname "$0")/../build/library_phase1" --scenario-dir "${1:-scenarios/basic}" --log-file "${2:-logs/phase1.log}" "${@:3}"
