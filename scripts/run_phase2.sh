#!/usr/bin/env bash
set -euo pipefail
"$(dirname "$0")/../build/library_phase2" --scenario-dir "${1:-scenarios/basic}" --log-file "${2:-logs/phase2.log}" "${@:3}"
