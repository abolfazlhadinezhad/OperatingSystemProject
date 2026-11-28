# Operating-system APIs used

* `fork()` creates the Creator's Library, clients, services, and handlers. A positive return is the child PID, zero identifies the child, and `-1` is failure. Copy-on-write means ordinary post-fork table updates are private.
* `waitpid()` reaps children and prevents zombies. `kill(SIGTERM)` requests shutdown; signal handlers only set an atomic flag, leaving C++ cleanup to normal control flow. `prctl(PR_SET_PDEATHSIG)` limits accidental orphan lifetime on Linux/WSL.
* `pipe2(O_CLOEXEC)` provides a readiness/control channel. The Library writes its bound port only after `bind/listen`; the Creator therefore does not rely on arbitrary startup sleeps.
* `socket`, `setsockopt(SO_REUSEADDR)`, `bind`, `listen`, `accept4`, `connect`, `send`, `recv`, `poll`, and `close` implement loopback TCP. Nonblocking descriptors plus poll deadlines handle partial I/O and prevent an unresponsive peer from freezing the process.
* `flock(LOCK_EX)` serializes complete log entries between processes. Each entry opens its own descriptor so inherited open-file-description behavior cannot bypass contention.
* `std::thread`, `join`, `std::mutex`, `std::shared_mutex`, `std::shared_lock`, and `std::unique_lock` implement Phase 2 workers, logger protection, and Readers–Writers access. RAII wrappers close descriptors and release locks.
