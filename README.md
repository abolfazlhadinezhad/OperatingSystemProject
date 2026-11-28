# Concurrent Library Management System

An Operating Systems final project in C++17 demonstrating POSIX processes, TCP sockets, process-safe logging, threads, and Readersâ€“Writers synchronization. The repository contains two independently executable architectures:

* **Phase 1 (`library_phase1`)**: a Creator process forks a Library process, separate User and Book service processes, one process per scenario client, and bounded request-handler processes. State stays authoritative in the service owners and every internal operation uses TCP.
* **Phase 2 (`library_phase2`)**: the Creator still forks a Library process and one Client process. The Client process creates one joinable thread per scenario file; the Library process creates bounded handler threads and owns shared Users and Books tables protected by independent `std::shared_mutex` wrappers.

The original instructor PDFs were not present in the supplied checkout, so `docs/requirements.md` explicitly records the provisional requirements source and all implementation assumptions.

## Build and run

On Ubuntu/WSL2:

```bash
sudo apt update
sudo apt install -y build-essential cmake ninja-build git python3
cmake --preset debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/library_phase1 --scenario-dir scenarios/basic --log-file logs/phase1.log
./build/library_phase2 --scenario-dir scenarios/basic --log-file logs/phase2.log
```

The main options are `--scenario-dir DIR`, `--log-file FILE`, `--port PORT` (`0` selects a kernel-assigned port), `--verbose`, and `--handlers N` (Phase 2; Phase 1 requires three). `--server-only --ready-file FILE` is useful for protocol inspection. `make build`, `make test`, `make phase1`, `make phase2`, and `make stress` are convenience targets.

## Scenario format

Each `.txt` filename is the deterministic username. Lines are `Register`, `Register_book Book_Title`, `Lend Book_Title`, `Return Book_Title`, or `Sleep 0.25`. Blank and `#` comment lines are ignored. Names are validated, Sleep accepts finite non-negative fractional seconds, and malformed lines are logged without crashing the simulation. Duplicate users/books fail consistently; a return must be made by the current borrower.

## Protocol and evidence

The external newline-delimited TCP protocol is documented in [docs/networking_protocol.md](docs/networking_protocol.md). Architecture, synchronization, APIs, execution, testing, and phase comparison are in [docs/architecture.md](docs/architecture.md), [docs/synchronization.md](docs/synchronization.md), [docs/system_calls.md](docs/system_calls.md), [docs/execution_guide.md](docs/execution_guide.md), and [docs/testing.md](docs/testing.md). The shared log contains millisecond timestamps, phase, PID/PPID/TID, component, operation, result, and lock events. See [README.fa.md](README.fa.md) for the Persian guide.

Course: OS 4041, NIT
Instructor: Dr. Ali Gholami Rudi  
Contact: gholamirudi@nit.ac.ir
