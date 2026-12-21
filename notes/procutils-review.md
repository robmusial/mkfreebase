# The procutils group

Built 2026-12-20 and 2026-12-21 on the Fedora workstation and the
MacBook. The group is `groups/procutils`: FreeBSD's programs that
read the process table, added by the owner on 2026-12-20.

## Contents

ps, pgrep and pkill, killall, w and uptime, top, and limits, which
shows and sets resource limits; with the static libsbuf and libxo
they link.

Left out: pwait (Phase 10, item 38), and the tools for FreeBSD's
kernel's own state (procstat, sockstat, fstat, vmstat, swapinfo).

## What the group needed

- **The process table:** FreeBSD's programs read `struct kinfo_proc`
  through libkvm and sysctl(3). `compat/kinfo_proc.c` fills it from
  `/proc` on Linux and from sysctl(3) and proc_pidinfo(3) on macOS;
  `compat/kvm.c` is the part of libkvm the programs use, and
  `compat/vmstats.c` answers top's processor, memory and swap
  counters. What the hosts do not give is approximated as
  `CONSIDERATIONS.md` ("Choices for a userland that stands alone")
  describes.
- **Jails:** there are none off FreeBSD. Jail 0 is the host; other
  names and IDs are not found, as on a FreeBSD system with no jails
  (`compat/jail.c`).
- **Limits:** setrlimit(2) lowers the soft limit to a lower hard
  limit, as FreeBSD's kernel does; the hosts refuse with EINVAL.
- **Patches:** w passes the length of the address family's
  structure where Linux has no `sa_len`; pgrep and pkill accept
  Linux's process IDs in pid files, which go above FreeBSD's
  `PID_MAX`.
- **Fixed in libmkfb on the way:** `NZERO` is FreeBSD's 0 (with
  glibc's 20 ps marked every process as high priority); signal(3)
  accepts `SIG_DFL` for SIGKILL and SIGSTOP, which made time(1)
  fail; `sys_signame` has `NSIG` entries, which killall reads.

## Test results

FreeBSD's tests (2026-12-21): 55 cases.

| Host | Passed | Failed | Skipped |
|---|---|---|---|
| Fedora | 47 | 6 | 2 |
| macOS | 50 | 3 | 2 |

- **pgrep -S** (both): it looks for FreeBSD's `[idle]` kernel
  process, which neither host has.
- **pgrep -f with long arguments** (Fedora): Linux limits one
  argument to 128 KB (`MAX_ARG_STRLEN`).
- **pgrep -n and -o** (Fedora): Linux gives start times in clock
  ticks (10 ms); the test starts two processes in the same tick.
- **limits' two CPU time cases:** on Fedora `/usr/bin/time` is GNU
  time, whose output differs; macOS's kernel sends SIGXCPU at the
  hard limit where FreeBSD's sends SIGKILL.

The project's own cases: 15, recorded on FreeBSD 15.2 (ps, pgrep and
pkill, killall, w, top, limits). They pass on both hosts.
