# Testing and verification

`ctest --test-dir build --output-on-failure` runs a parser unit probe and a Python integration test. The integration test runs both phases with a real client scenario, malformed requests, a server-only readiness handshake, duplicate registration, and deliberately split TCP writes. `tests/stress.py --clients N` creates deterministic scenarios, runs both executables, and reports request count, successes, unexpected errors, duration, and exit status.

Observed WSL2 run (GCC 15.2, Debug, 2026-11-28): all three CTest tests passed. Stress with 10 clients completed for both phases with return code 0 and zero unexpected errors. The latest workload reported 31 completed handler requests, with 13 successful Phase 1 requests and 15 successful Phase 2 requests; business failures are expected when concurrent clients race to register or borrow the same title. A full 1/3/5/10/25/50/100 matrix and sanitizer runs remain unperformed.

Inspect processes with `pstree -p` and `ps -eLf`, sockets with `ss -ltnp`, and system calls with `strace -f -e trace=process,network,file`. `tests/integration.py` uses bounded subprocess timeouts to catch hangs.
