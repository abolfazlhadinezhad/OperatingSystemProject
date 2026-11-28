# Implementation decisions

The instructor PDFs were absent, so decisions that commonly vary between course sections are explicit: duplicate user/book names fail; scenario filename stems are usernames; book registration needs no authentication; returns require current borrower ownership; invalid command lines are logged and do not abort other clients; a malformed network request receives `failure`; no fairness guarantee is claimed for `std::shared_mutex`; and port `0` is supported for repeatable tests.

The project favors a small newline protocol over a binary frame because it is inspectable with netcat and makes partial stream handling visible. `flock` is opened independently for each log entry because descriptors inherited through fork can share open-file descriptions. Phase 2 does not hold Users and Books locks simultaneously, which makes lock ordering trivial and avoids deadlock.
