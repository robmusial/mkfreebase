# The archivers group

Built 2026-12-20 on the Fedora workstation and the MacBook. The group
is `groups/archivers`: pax and FreeBSD's compressors.

## Contents

pax, bzip2 with bzip2recover, compress (and uncompress), gzip with
its links (gunzip, zcat, gzcat, zdiff, zmore and the others), xz
with its links (unxz, xzcat, lzma, unlzma, lzcat), xzdec (lzdec) and
lzmainfo.

tar, cpio and unzip come from libarchive and the zstd command from
zstd, large imports with their own releases, which were left out
(decided 2026-12-19) until revision 4; see "Revision 4" below.

## Libraries

gzip links zlib, liblzma, libzstd and libbz2. The host's copy is
used where the host has one (decided 2026-12-19); otherwise
`build.sh` stages FreeBSD's own copy as a static library. On macOS
liblzma and libzstd are FreeBSD's: macOS has neither. FreeBSD builds
libzstd as a private library, `libprivatezstd`, and the staged copy
keeps that name.

## What the group needed

- **FreeBSD's `/dev/stdin`, `/dev/stdout` and `/dev/stderr`:** on
  FreeBSD they are devfs character devices that duplicate the
  descriptor. Linux reopens the file the descriptor names, with a new
  offset, which made compress write nothing to a redirected
  `/dev/stdout`; macOS's stat(2) reports the file behind the
  descriptor, so compress took `/dev/stdout` for a regular file and
  removed its input. libmkfb gives FreeBSD's behaviour on both
  (`compat/devfd.c`, `compat/darwin_stat.c`).
- **pax:** `_PATH_DEFTAPE`, FreeBSD's `struct mtget` and `MTIOCGET`
  on macOS (pax asks a device whether it is a tape), and
  `sigset_t` from `<sys/types.h>` on macOS.
- **liblzma:** `pthread_condattr_setclock(3)` and `posix_fadvise(2)`,
  which macOS lacks, are turned off by feature test in overrides of
  its configuration headers. The static liblzma needs libmd.
- **pax's tests** run sed scripts, which needs FreeBSD's sed (built
  as a build tool), and Perl at `/usr/local/bin/perl`; the host's
  `/usr/bin/perl` is used.

## Test results

FreeBSD's tests (2026-12-20): 24 cases on Fedora and 18 on macOS (pax
has no tests there before it built), all passed. The project's own
cases: 2 (`tests/usr.bin/bzip2`, `tests/usr.bin/xz`), which pass on
both hosts.

## Revision 4 (2026-12-21)

The owner's goal of a userland that stands alone brought in
libarchive's programs and the zstd command: tar (bsdtar), cpio
(bsdcpio), unzip (bsdunzip) and bsdcat, built from
`contrib/libarchive` as FreeBSD builds them, and zstd with its links
(unzstd, zstdcat, zstdmt).

- **libarchive's configuration** is FreeBSD's `config_freebsd.h`
  with what the host lacks taken out
  (`compat/override/lib/libarchive/config_freebsd.h`): FreeBSD's
  ACLs and extattr(2) (extended attributes use the host's xattr
  interface, as libarchive's own configure chooses), expat (so the
  xar format is left out), and on macOS futimesat(2). The programs
  and their tests read it too; until 2026-12-21 they read FreeBSD's.
- **File flags on Linux:** libarchive reads and restores the ext2
  attributes (`nodump` and the rest) with `FS_IOC_GETFLAGS` and
  `FS_IOC_SETFLAGS`, as its configure chooses on Linux. FreeBSD's
  cross-build `<sys/stat.h>` defines the BSD flag values, which made
  libarchive's names stand for them and `tar -x --fflags` fail with
  "Operation not supported"; the override takes them out.
- **cpio's tests** build cmdline.c with cpio's recorded patch (the
  type `struct option`, which `<getopt.h>` declares too).

FreeBSD's tests of the group with the additions (built from the
repository, 2026-12-21): 199 cases on each host, all passed. The project's own cases: 2, which pass on both
hosts.
