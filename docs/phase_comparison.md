# Phase comparison

| Concept | Phase 1 | Phase 2 |
|---|---|---|
| Clients | One process per file | Threads in one Client process |
| Handlers | Forked processes | Joinable threads |
| Tables | User/Book service process ownership | Library-process shared tables |
| Internal communication | TCP sockets | Direct C++ calls under RW locks |
| Isolation | Separate address spaces | Shared address space within each process |
| Logging | `flock` | `flock` plus process-local mutex |
| Main synchronization | Service serialization and IPC | `std::shared_mutex` readers/writers |

Processes provide stronger fault isolation but pay fork/address-space and TCP service overhead. Threads share memory and are cheaper to create, but one memory bug can affect the whole process and synchronization is more demanding. This repository does not claim one phase is faster from a single small run; comparable benchmark data should be collected with `tests/stress.py` and recorded with its environment.
