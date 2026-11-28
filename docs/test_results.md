# Test results

Environment: WSL2 Ubuntu, Linux 6.18.58.1-microsoft-standard-WSL2, GCC 15.2, Debug/Ninja, 2026-11-28.

`ctest --test-dir build --output-on-failure` passed all three registered tests: parser validation, Readers–Writers atomic-lend contention (12 contenders, one success), and two-phase integration (real clients, readiness, malformed request, duplicate registration, split TCP writes). The latest `tests/stress.py --clients 10` run completed both phases with return code 0 and zero unexpected errors. It emitted 31 handler completions: 13 business successes in Phase 1 and 15 in Phase 2; the remaining outcomes were legitimate contention/availability failures. No sanitizer run or 25/50/100-client matrix was performed in this environment.
