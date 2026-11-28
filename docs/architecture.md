# Architecture

## Phase 1

```mermaid
flowchart TD
 C[Creator process] --> L[Library process]
 L --> U[User service process\nUsers table]
 L --> B[Book service process\nBooks table]
 L --> H1[Handler process]
 L --> H2[Handler process]
 C --> C1[Client process per scenario]
 C1 -->|TCP| L
 H1 -->|TCP auth| U
 H1 -->|TCP book operation| B
```

The Creator creates the Library and waits on a readiness pipe before forking clients. The Library accepts only up to three active handlers; the kernel listen backlog retains later connections. It reaps handlers and terminates service children during shutdown. Because forked address spaces do not share ordinary C++ memory, services—not handlers—own authoritative tables.

## Phase 2

```mermaid
flowchart TD
 C[Creator process] --> L[Library process]
 C --> CP[Client process]
 CP --> CT1[Client thread]
 CP --> CT2[Client thread]
 L --> HT1[Handler thread]
 L --> HT2[Handler thread]
 L --> U[(Users table + shared_mutex)]
 L --> B[(Books table + shared_mutex)]
 CT1 -->|TCP| L
 HT1 --> U
 HT1 --> B
```

The handler pool is bounded by three by default. Each thread is joinable. Authentication takes a shared Users lock, then the Books operation takes its lock; no operation nests the two locks. A lending check and update occur under one exclusive Books lock.

## Lifecycle and shutdown

```mermaid
sequenceDiagram
 participant C as Creator
 participant L as Library
 participant X as Client(s)
 C->>L: fork + readiness pipe
 L-->>C: bound port
 C->>X: fork process(es)
 X->>L: TCP request lines
 L-->>X: success/failure line
 X-->>C: exit
 C->>L: close control pipe / SIGTERM
 L->>L: join/reap handlers and services
 L-->>C: exit; waitpid
```

Logging is a separate `open` + `flock(LOCK_EX)` + complete `write` per line. A C++ mutex protects threads within one process, while `flock` protects the file across processes. Ordinary `std::mutex` would not synchronize independent address spaces.
