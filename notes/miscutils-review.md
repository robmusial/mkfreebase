# The miscutils group

Built 2026-12-20 on the Fedora workstation and the MacBook. The group
is `groups/miscutils`: FreeBSD's small general commands that no other
group holds.

## Contents

domainname, uuidgen, rcorder, the sh builtins as programs (alias,
cd, command and the others), banner, biff, caesar with rot13,
calendar, cap_mkdb, enigma, file2c, fortune with strfile, unstr and
its data files, fsync, getconf, getent, bc and dc (Gavin Howard's,
`usr.bin/gh-bc`), jot, leave, lockf, logger, mesg, ministat, morse,
ncal (cal), number, pagesize, perror, pom, primes, random, renice,
script, time, ts, units, whereis and which. FreeBSD's default build
installs the games among them, so the group does too.

pwait is left out: it waits for any process with kqueue's
`EVFILT_PROC` and prints its exit status, which Linux gives only for
a child.

## What the group needed

- **`sysctl` names:** `kern.clockrate` (time, script) and
  `user.cs_path` (getconf, which).
- **`O_EXLOCK` and `O_SHLOCK`** for open(2) on Linux (lockf), with
  flock(2).
- **`getlocalbase(3)`** (calendar), FreeBSD's `/usr/local` unless
  `LOCALBASE` is set.
- **uuidgen:** version 1 identifiers with a random multicast node
  address, from FreeBSD's `lib/libc/uuid`.
- **crypt formats:** `crypt_set_format(3)` accepts FreeBSD's format
  names; the hashing is the host's crypt(3).
- **getent on Linux:** glibc's utmpx keeps the time in an unsigned
  32-bit field on Fedora 44; `ctime(3)` of it gets a wrapper.
- **The build order:** fortune's data files are made with strfile,
  which the same group builds; `build.sh build` now builds a failed
  directory once more, alone, after the parallel pass.
- **Paths below the install root** (recorded patches): calendar's
  and fortune's data, units' `units.lib`, look's words, rot13's
  `/usr/bin/caesar`, and logger's socket address length, which it
  took from `ss_len`.
- **FreeBSD's qsort(3)** on both hosts: qsort is not stable, and
  rcorder printed files with equal sequence numbers in the host's
  order (`compat/qsort.c`).
- **rcorder** reads an uninitialized `sequence` for files named in
  `BEFORE:` (`make_fake_provision()`); FreeBSD's malloc returns
  zeroed memory there, glibc's does not. A recorded patch sets it.
  Even on FreeBSD the order then depends on what malloc returns, so
  the recorded case leaves the affected order out.
- **perror** prints the message of a FreeBSD error number, which is
  not the host's number for the same error; it now uses FreeBSD's
  table (`compat/override/compat/perror_errnum.h`).
- **macOS:** calendar opens its directory with `O_PATH`, which macOS
  lacks (`O_SEARCH` for calendar only: other programs use `O_PATH`
  on regular files where the host has it), and getent's
  `IN6ADDRSZ`.

## Test results

FreeBSD's tests (2026-12-20): 217 cases on Fedora, 213 passed, 2
skipped (renice as root) and 2 failed; on macOS 186 cases before
calendar and getent built there, 182 passed. The failures are
lockf's `fdlockspin`, which needs ktrace(1), and `termchild`, which
needs FreeBSD's pgrep; neither is built.

The project's own cases: 26, one for each program without FreeBSD
tests, recorded on FreeBSD 15.2. They pass on Fedora; their first run
found the rcorder, rot13, perror and qsort differences above.
