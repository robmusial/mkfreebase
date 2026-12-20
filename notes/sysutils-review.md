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
(nmtree), which the build already used as one of its tools.

Left out: pwd_mkdb and pw, which rewrite FreeBSD's account databases;
certctl, which manages the trust store in `/etc/ssl` that the host's
OpenSSL reads. Not here yet: newsyslog, which needs FreeBSD's
glob(3), whose ranges use the C library's collation data; the UFS
tools (newfs, fsck_ffs, dumpfs, tunefs, growfs, fsdb, dump,
restore), whose libufs needs more of FreeBSD's kernel headers
(`ufs/ufs/extattr.h`, `sys/gsb_crc32.h`, `dbtob`, `EINTEGRITY`) and
which ask FreeBSD's kernel about mounted file systems.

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
- **freebsd-version -r** prints the running kernel's release with
  uname -r, not with sysctl(8) (a recorded patch).

## Test results

See the end of this file for the numbers of the latest run.
