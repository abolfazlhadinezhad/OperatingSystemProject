# Synchronization

Phase 1 avoids shared mutable table copies: User Service serializes Users Table transactions and Book Service serializes Books Table transactions. Handler processes communicate through TCP, so a handler cannot update a stale forked table. The shared log is the cross-process file resource and is protected with an independently opened descriptor and `flock`.

Phase 2 has two independent `RWLock` wrappers around `std::shared_mutex`. User lookup/authentication takes `std::shared_lock`; registration takes `std::unique_lock`. Book availability reads use a shared lock, while registration, lending, and returning use an exclusive lock. In `BooksTable::lend`, lookup, availability test, borrower assignment, and state change are one critical section. Thus simultaneous attempts for one available title yield exactly one success.

Authentication is performed and its shared lock released before acquiring the Books lock. No operation acquires both table locks, preventing circular wait and minimizing lock hold time. `std::shared_mutex` provides mutual exclusion and concurrent readers but does not promise starvation freedom on every implementation. RAII lock guards release locks on normal and exceptional exits. Lock contention and acquisition/release are logged.
