#!/usr/bin/env bash
set -euo pipefail
cmake --preset debug
cmake --build build --parallel
