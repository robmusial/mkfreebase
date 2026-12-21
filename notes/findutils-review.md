# The findutils group

The first group of roadmap step 22, started 2026-12-19 on the Fedora
workstation and the MacBook. The group is `groups/findutils`: find,
xargs, locate with its helper programs and scripts (updatedb), and
lsvfs.

## Contents

| Directory | Installs |
|---|---|
| `usr.bin/find` | `usr/bin/find` |
| `usr.bin/xargs` | `usr/bin/xargs` |
| `usr.bin/locate/locate` | `usr/bin/locate`, `usr/libexec/locate.updatedb`, `locate.mklocatedb`, `locate.concatdb`, `etc/locate.rc` |
| `usr.bin/locate/bigram` | `usr/libexec/locate.bigram` |
| `usr.bin/locate/code` | `usr/libexec/locate.code` |
| `usr.bin/lsvfs` | `usr/bin/lsvfs` |

lsvfs is in the group because updatedb runs it to choose the file
systems it indexes. It was classed "kernel" in step 4; with libmkfb's
`vfs.conflist` it builds and works on both hosts, so it is reclassed
portable. GNU findutils has no counterpart.

## What the group needed

- **FreeBSD's own files below the install root.** locate names its
  database (`/var/db/locate.database`) in its own `pathnames.h`,
  which no compatibility header can replace, and updatedb and the
  other scripts name `/etc/locate.rc`, `/usr/libexec` and the
  database. Four recorded patches move them below the install root
  with `@MKFB_ROOT@` (`notes/build-design.md`, "Patches"); with the
  root `/` the files are FreeBSD's. The scripts also put the install
  root's `bin` directories first in `PATH`, so that updatedb runs
  FreeBSD's find (`find -s`) and sort, not the host's.
- **Configuration files.** FreeBSD installs `etc/locate.rc` with
  `installconfig`, not with `install`; `build.sh install` now
  installs configuration files that are missing and keeps those that
  exist. The directories `bsd.dirs.mk` creates were owned by `root`
  and `wheel` whatever `INSTALL_AS_USER` said; `mk/mkfb.post.mk`
  maps them.
- **`/var` below the install root:** the install creates the
  directories of `etc/mtree/BSD.var.dist`, among them `var/db`.
- **The reference count of `vfs.conflist`.** updatedb keeps the file
  system types that `lsvfs` shows with a reference count above 0,
  that is, with mounts. libmkfb gave every type 0, so updatedb
  refused to run ("empty variable FILESYSTEMS"); it now counts the
  mounts of each type, on both hosts.
- **macOS's file system type flags:** lsvfs names all of FreeBSD's
  `VFCF_` flags, which the macOS header now has.

## A coreutils bug found on the way

updatedb on Fedora failed with "cat: ...: Cross-device link": its
temporary file is on `/tmp` (tmpfs) and the database on the home
directory's file system. FreeBSD's cat and cp copy regular files
with `copy_file_range(2)`, which on Linux fails with `EXDEV` between
two file systems and on FreeBSD does not. So the released
`coreutils-15.2` cannot copy a file from `/tmp` to a home directory
on Fedora with cp or cat. libmkfb now copies with read(2) and
write(2) where Linux refuses. FreeBSD's tests work within one file
system and do not show it; a test recorded on FreeBSD now does
(`tests/bin/cp`, `tests/bin/cat`).

The same work showed that `NOTICES` leaves out the patched files,
which are compiled from copies in the object directory; they are now
listed as the FreeBSD files they come from.

## Test results

FreeBSD's tests of find and xargs (2026-12-20):

| Host | Cases | Passed | Failed | Skipped |
|---|---|---|---|---|
| Fedora x86_64 | 25 | 24 | 1 | 2 |
| macOS arm64, plain `PATH` | 27 | 25 | 1 | 1 |

- **xargs_nargmax** (Fedora) reads `kern.argmax` with FreeBSD's
  sysctl(8), which is not built: it needs `jail.h` and the kernel's
  sysctl introspection (`sysctl.oidfmt` and the others), which
  libmkfb does not emulate. On macOS the host's `/usr/sbin/sysctl`
  answers and the case passes. A difference of the test environment.
- **find_xattr** (macOS) expects a new directory to have no extended
  attributes; macOS gives every directory a process creates
  `com.apple.provenance`. A host difference.

The project's own cases (2026-12-20): 3, for find and xargs
(`tests/usr.bin/find`, `tests/usr.bin/xargs`), which pass on both
hosts. They showed that **xargs on macOS did not see a command that
could not be executed**: no message, and exit status 1 where FreeBSD
gives 126 or 127. xargs learns of the failed exec from a variable
the child sets after `vfork(2)`, and macOS's `vfork` gives the child
a copy of the memory, as `fork` does. A recorded patch keeps the
variable in a shared mapping (`patches/usr.bin/xargs/xargs.c.patch`).

locate, lsvfs and updatedb have no FreeBSD tests. They were checked
by hand on both hosts: updatedb builds a database of a tree below the
working directory, `locate` and `locate -S` read it, and lsvfs lists
the host's file system types with their mount counts. The project's
own cases do not cover them yet: their output depends on the host's
file systems.

The group's first release, `findutils-15.2_1`, was made on
2026-12-20; a group's first release takes the project's revision of
the day (`notes/decisions.md`, "Phase 6 choices").

## Results on 2026-12-21

Built from the repository (`main`, the state prepared for revision
4) on both hosts, with every group installed below one root.

| Host | Cases | Passed | Failed | Skipped | Expected failures | Broken | Recorded cases passed |
|---|---|---|---|---|---|---|---|
| Fedora | 27 | 24 | 1 | 2 | 0 | 0 | 3 of 3 |
| macOS | 27 | 25 | 1 | 1 | 0 | 0 | 3 of 3 |
