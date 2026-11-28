# Troubleshooting

* **`bind: Address already in use`**: stop an earlier run (`pkill library_phase1; pkill library_phase2` only in a dedicated test environment), inspect `ss -ltnp`, or use `--port 0`.
* **Readiness timeout**: run from the repository root, check `logs/`, and confirm that the executable is a Linux build inside WSL rather than a Windows binary.
* **No clients discovered**: files must be regular `.txt` files and their stems must pass the documented name grammar.
* **A business failure**: inspect the corresponding `CLIENT RESULT` and `HANDLER REQUEST_COMPLETE` lines. Duplicate registration, unavailable book, invalid ID, and wrong borrower are expected failures.
* **A test timeout**: terminate the test process, inspect `pstree -p` and `ss -ltnp`, then rerun with `--server-only --ready-file /tmp/library.ready --verbose`. Integration tests use bounded timeouts specifically to expose hangs.
* **PDF tool unavailable**: keep the Markdown sources and run `python3 scripts/generate_docs.py` after installing the optional `weasyprint` package. Core CMake builds do not depend on it.
