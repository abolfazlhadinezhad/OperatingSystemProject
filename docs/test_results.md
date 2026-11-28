# Test results

Environment: WSL2 Ubuntu, Linux 6.18.58.1-microsoft-standard-WSL2, GCC 15.2, Debug/Ninja, 2026-11-28.

`ctest --test-dir build --output-on-failure` passed all three registered tests: parser validation, Readers–Writers atomic-lend contention (12 contenders, one success), and two-phase integration (real clients, readiness, malformed request, duplicate registration, split TCP writes). `tests/stress.py --clients 10` completed Phase 1 and Phase 2 with return code 0 and zero unexpected errors; the measured workload emitted 31 completed handler requests in each run. No sanitizer run or 25/50/100-client matrix was performed in this environment, so no results are claimed for those workloads.
