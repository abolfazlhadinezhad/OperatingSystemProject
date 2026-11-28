# Phase 1 implementation

`src/phase1/server.cpp` contains the Library event loop, User/Book service event loop, and forked handler path. `src/common/runtime.cpp` owns Creator supervision, readiness/control pipes, client fork, signal setup, and `waitpid`. A handler receives one external command, authenticates through User Service when needed, then asks Book Service to execute the operation. Service ownership prevents a handler's private post-fork memory from becoming authoritative.

The default handler capacity is exactly three. The listener backlog retains additional connections while the Library waits for a handler slot. On shutdown the Library terminates and waits for every handler and both services; the Creator then waits for the Library and clients.
