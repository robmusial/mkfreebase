# The sysutils group

Built 2026-12-20 on the Fedora workstation and the MacBook. The group
is `groups/sysutils`: FreeBSD's tools that make and read file system
and disk images, compile time zones, check distributions and binary
differences, and the small administration tools that work on files.

## Contents

makefs, mkimg, mkuzip, etdump, newfs_msdos and fsck_msdosfs (on
image files), bsdiff and bspatch, vtfontcvt, zic and zdump, chkgrp,
ckdist, crunchgen and crunchide, fifolog, manctl, nologin, rmt,
services_mkdb, uefisign, chroot, mknod and freebsd-version.

Left out: pwd_mkdb and pw, which rewrite FreeBSD's account databases;
certctl, which manages the trust store in `/etc/ssl` that the host's
OpenSSL reads. newsyslog is not here yet: it needs FreeBSD's
glob(3), whose ranges use the C library's collation data.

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
