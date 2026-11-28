# TCP protocol

The external protocol is one line per connection, terminated by `\n`; the server sends exactly one response line. `send_line` loops across partial sends and `receive_line` reads until the delimiter with a 1024-byte limit and a finite poll deadline. `EINTR`, disconnects, NUL bytes, malformed tokens, and timeout errors are controlled failures.

| Request | Success | Failure |
|---|---|---|
| `register_user user` | `success <id>` | `failure` |
| `register_book title` | `success` | `failure` |
| `lend_book <id> title` | `success` | `failure` |
| `return_book <id> title` | `success` | `failure` |

Phase 1 handlers use `auth <id>` on the User Service and the four book/user operations on their respective internal service listener. Internal service ports are selected dynamically unless `--user-port` and `--book-port` are supplied. All sockets bind to loopback.
