# The sysutils group

Built 2026-12-20 on the Fedora workstation and the MacBook. The group
is `groups/sysutils`: FreeBSD's tools that make and read file system
and disk images, compile time zones, check distributions and binary
differences, and the small administration tools that work on files.

## Contents

makefs, mkimg, mkuzip, etdump, newfs_msdos and fsck_msdosfs (on
image files), bsdiff and bspatch, vtfontcvt, zic and zdump, chkgrp,
ckdist, crunchgen and crunchide, fifolog, manctl, nologin, rmt,
services_mkdb, uefisign, chroot, mknod, freebsd-version and mtree
(nmtree), which the build already used as one of its tools; and,
since 2026-12-20, cron with crontab, at (atq, atrm, batch) with
atrun, daemon and newsyslog.

Left out: pwd_mkdb and pw, which rewrite FreeBSD's account databases;
certctl, which manages the trust store in `/etc/ssl` that the host's
OpenSSL reads. Not here yet: the UFS tools (newfs, fsck_ffs, dumpfs,
tunefs, growfs, fsdb, dump, restore), whose libufs needs more of
FreeBSD's kernel headers (`ufs/ufs/extattr.h`, `sys/gsb_crc32.h`,
`dbtob`, `EINTEGRITY`) and which ask FreeBSD's kernel about mounted
file systems.

## What the group needed

- **bspatch** calls `cap_enter(2)` itself and exits when it fails,
  as it does on every host without Capsicum; it is built with its
  own `WITHOUT_CAPSICUM`.
- **services_mkdb's** `installconfig` runs the program just built
  to make `var/db/services.db`; the configuration stage has
  FreeBSD's distribution directories.
- **mkimg's tests** make their data with jot(1), now one of the
  build's tools.
- **ckdist:** `sys_errlist`; **chkgrp:** the `_PWF_` names;
  **fifolog:** `DIOCGSECTORSIZE` and `<sys/dirent.h>` on Linux.
- **newfs_msdos:** FreeBSD's `<sys/fdcio.h>` and `<sys/disklabel.h>`
  and getdiskbyname(3); the firmware geometry requests fail on
  other systems and it takes its defaults, as for an image file.
- **chroot -n:** `PROC_NO_NEW_PRIVS_CTL`, which is Linux's
  `PR_SET_NO_NEW_PRIVS`.
- **macOS** (first built there 2026-12-20): FreeBSD's disk requests
  for newfs_msdos, mkuzip and fifolog (`DIOCGSECTORSIZE` is macOS's
  `DKIOCGETBLOCKSIZE`; the others fail, as on a regular file) and
  `SF_SNAPSHOT`. uefisign needs OpenSSL and is left out on a host
  without its headers (a stock Mac), as FreeBSD's build without
  OpenSSL leaves it out.
- **freebsd-version -r** prints the running kernel's release with
  uname -r, not with sysctl(8) (a recorded patch).
- **daemon** (2026-12-20): kqueue(2) with `EVFILT_SIGNAL` and
  `EVFILT_TIMER`, kqueuex(2), pidfile(3) and `MADV_PROTECT` (which
  fails, as for a user on FreeBSD). Its tests found that libmkfb's
  kqueue on Linux went on reporting a pipe daemon had closed; kevent
  now drops the registrations of closed descriptors, as FreeBSD
  does.
- **newsyslog:** on Linux, a glob_t with FreeBSD's `gl_matchc`
  around glibc's glob(3); its configuration and FreeBSD's
  compressors below the install root (a recorded patch). syslogd's
  pid file and zstd stay the host's.
- **cron and crontab:** the spool (`CRONDIR`) below the install
  root from the build, and the pid file and system crontabs by a
  recorded patch; crontab compares with that system crontab (a
  patch); do_command.c declares `environ` with the wrong type, which
  glibc's own declaration shows (a patch). cron calls OpenPAM's
  openpam_nullconv(3) and openpam_free_envlist(3), which libmkfb's
  `security/openpam.h` gives on Linux-PAM.
- **at and atrun** are compiled with `__FreeBSD__` defined, which
  selects their FreeBSD code; the spools are below the install root
  (`mk/mkfb.post.mk`), and so is atrun in its cron.d entry (a
  patch).
- cron and atrun need PAM's headers and are left out without them,
  as on Fedora without pam-devel. cron, crontab, at and atrun work
  as root only, as on FreeBSD, where crontab and at are setuid
  root.

## Test results

FreeBSD's tests (2026-12-20, with cron, at, daemon and newsyslog):

| Host | Cases | Passed | Failed | Skipped |
|---|---|---|---|---|
| Fedora | 464 | 378 | 80 | 6 |
| macOS | 433 | 383 | 44 | 6 |

The failures:

- makefs, 53 on Fedora and 23 on macOS: the cases mount the images
  they make, with mdconfig(8) and FreeBSD's file systems;
- mkimg, 20 on Fedora: the VMDK cases compare compressed images, and
  the host's zlib (zlib-ng on Fedora) compresses to other bytes than
  FreeBSD's zlib;
- mtree, 2: a directory's link count, which btrfs (always 1) and
  APFS report differently from FreeBSD's file systems (the cases pass
  on tmpfs);
- daemon, 5 on Fedora and 3 on macOS: the cases read the process
  title and the processes with ps(1), the host's, whose output
  differs from FreeBSD's;
- newsyslog, 16 on macOS: the zstd cases. newsyslog ran
  `/usr/bin/zstd`, and macOS has no zstd. All 186 cases pass on
  Fedora. Fixed on 2026-12-21 (see below).

The project's own cases: 12 on Fedora and 13 on macOS, recorded on
FreeBSD 15.2, for the programs without FreeBSD tests (cron, crontab
and at have none). cron's case runs only where cron is built, which
needs PAM's headers (macOS here). They pass on both hosts.

## Results on 2026-12-21

Built from the repository (`main`, the state prepared for revision
4) on both hosts, with every group installed below one root.

| Host | Cases | Passed | Failed | Skipped | Expected failures | Broken | Recorded cases passed |
|---|---|---|---|---|---|---|---|
| Fedora | 511 | 401 | 78 | 32 | 0 | 0 | 12 of 12 |
| macOS | 480 | 420 | 28 | 32 | 0 | 0 | 13 of 13 |

The failures: makefs's cases mount the images they make (53 on
Fedora, 23 on macOS); mkimg's compare images compressed with
FreeBSD's zlib (20, Fedora); daemon's read the host's ps (3); and
mtree's two `-c` cases need the link count of a directory as
FreeBSD's file systems give it, which btrfs and APFS do not (2).
newsyslog's zstd cases pass on macOS since newsyslog runs the
install root's zstd (archivers), not `/usr/bin/zstd`.
