#!/usr/bin/env bash
set -euo pipefail
ps -eLf | awk 'NR==1 || /library_phase/ && !/awk/'
ss -ltnp | awk 'NR==1 || /library_phase/'
