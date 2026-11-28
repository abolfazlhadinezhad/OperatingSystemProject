# Phase 2 implementation

`src/phase2/server.cpp` keeps the Library as a separate process but stores `UsersTable` and `BooksTable` in its address space. Each accepted connection becomes a joinable handler thread up to the configured capacity (three by default). The Client Process creates one thread per scenario file and joins all of them before exit.

`UsersTable` and `BooksTable` each own an independent `RWLock`. Authentication uses a shared lock; registration and all book state changes use an exclusive lock. The Library never forks after its handler threads exist. The Creator forks the Library and Client processes before either initializes worker threads.
