# Requirements and traceability

## Specification availability

Neither `OS-Final-Project-Phase-1(1).pdf` nor `OS-Final-Project-Phase-2.pdf` was present in the supplied repository on 2026-11-28. No instructor PDF or architectural diagram has been inspected. The user's complete master prompt is the **provisional specification**. PDF-specific compliance remains unverified until those documents are supplied. No private course material is published.

## Explicit requirements from the provisional specification

| ID | Requirement | Implementation | Verification |
|---|---|---|---|
| R01 | Creator forks, readiness handshake, waits and shutdown | common/runtime.cpp, phase1/server.cpp, phase2/server.cpp | integration.py: lifecycle, signals, repeat |
| R02 | Phase 1 library, two state-owning services, per-file clients, dynamic handlers | phase1/server.cpp, common/runtime.cpp | integration.py: hierarchy, capacity |
| R03 | Three simultaneous handlers, safely wait for more | both server.cpp | integration.py: bounded concurrency |
| R04 | Internal phase 1 TCP; authoritative tables | phase1/server.cpp, common/tables.cpp | integration.py: functional, race |
| R05 | Phase 2 two child processes, client threads, handler threads | phase2/server.cpp, common/runtime.cpp | integration.py: hierarchy, threads |
| R06 | Separate Readers–Writers locks, atomic book changes | common/tables.cpp, common/rw_lock.hpp | rw_tests.cpp; integration.py: race |
| R07 | Exact four external requests and success/failure | common/protocol.cpp | integration.py: T01–T16, T20 |
| R08 | Command files, independent identity, fractional Sleep, errors | common/client.cpp | unit_tests.cpp; integration.py: T17–T19 |
| R09 | Framed TCP, partial I/O, limits, EINTR, timeouts, RAII | common/net.cpp | integration.py: T20–T22, timeout, bind failure |
| R10 | Unique users, consistent books, ownership on return | common/tables.cpp | unit_tests.cpp; integration.py: T01–T16, race |
| R11 | Synchronized shared log, process/thread identity, lock events | common/logger.cpp, common/rw_lock.hpp | integration.py: log integrity |
| R12 | Signals, no zombies/orphans, joins, bounded cleanup | common/runtime.cpp, both servers | integration.py: lifecycle, signals, repeat |
| R13 | CMake, warnings, Debug/Release, CTest, sanitizers | CMakeLists.txt, presets, CI | recorded build/test output |
| R14 | Stress 1/3/5/10/25/50/100 clients and real metrics | tests/stress.py | benchmarks CSV and raw evidence |
| R15 | English/Persian guides, architecture, OS APIs, defense ≥50 Q&A | README files, docs/*.md | documentation validation |
| R16 | Visuals, six PDFs, evidence, charts, reproducibility, archive | scripts/generate_docs.py, scripts/package.sh | PDF page inspection, archive verification |
| R17 | Small commits/pushes, final main synchronized | Git history | local/remote commit comparison |

Paths above are relative to `src/`, `include/`, or `tests/` where appropriate. Detailed named test cases are documented in testing.md.

## Implementation assumptions (not verified instructor requirements)

* Duplicate usernames and book titles fail. Names/titles are single nonempty tokens of at most 128 ASCII letters, digits, `_`, `-`, or `.`. IDs are positive decimal integers.
* Username is the scenario filename stem; duplicate stems are rejected before startup. Files have `.txt` extension, sorted by filename.
* One newline request/response per TCP connection. Queued connections wait in the kernel backlog; the library accepts only when capacity is free.
* Phase 1 services serialize transactions in their own event loops. This is intentional authoritative ownership, not a sequential external request server.
* Phase 2 uses a bounded pool of three joinable handler threads. No cross-table lock nesting: authenticate first, release Users lock, then lock Books. Users cannot be removed.
* A return must come from the current borrower. Registration of books needs no authentication.
* All-invalid scenario files produce a nonzero run status; protocol business failures are counted separately from transport/parser failures.

## Additional reliability improvements

RAII descriptors, independently opened `flock` descriptors per log entry, poll-based readiness/control pipes, finite socket deadlines, strict parsing, stop signals, bounded handler instrumentation, and deterministic barrier-driven tests. `std::shared_mutex` fairness is implementation-defined; starvation freedom is not promised.

## Optional deliverables

Local HTML documentation and PDF generation are supporting tools. A hosted release and slide deck depend on available tools and permissions; neither substitutes for the C++ implementation. Documentation generation dependencies are separate from core compilation.
