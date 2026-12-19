# The build infrastructure

The design of roadmap step 6, as built in Phases 1 to 4 (2026-12-19).
`CONSIDERATIONS.md` records the decisions in short, under "Build
design"; this note describes the pieces and the reasons. The sources
are `build.sh`, `mk/`, `compat/`, `patches/`, `groups/` and
`scripts/tests.sh`.

## Overview

One entry point, `build.sh`, in the role of NetBSD's `build.sh`. It
bootstraps FreeBSD's bmake, builds FreeBSD's own build tools, builds
the compatibility library and the FreeBSD libraries a group needs
into a stage directory, and builds and installs a group of programs
with FreeBSD's own Makefiles and `share/mk`. Nothing in the FreeBSD
tree is changed; everything the build writes is below one object
directory.

```mermaid
flowchart TD
    A[build.sh] --> B[bmake from contrib/bmake]
    B --> C[bmake wrapper: environment and -m paths]
    C --> D[tools/build: libegacy and headers into the stage]
    D --> E[compat/configure.sh: mkfb_config.h, src.conf.host]
    E --> F[compat: libmkfb into the stage]
    F --> G[FreeBSD install, mtree, yacc as build tools]
    G --> H[group libraries into the stage, static]
    H --> I[group programs, FreeBSD Makefiles unchanged]
    I --> J[install below the install root]
    I --> K[tests: ATF, test programs into the test root]
    K --> L[scripts/tests.sh against the install root]
```

## The entry point

`build.sh` is POSIX sh with `local` (decided 2026-12-19). It
re-executes itself under a shell that has `local` if the one running
it lacks it. Options follow NetBSD's letters where the meaning is the
same; `-p` sets the install root:

| Option | Meaning |
|---|---|
| `-D destdir` | stage the install below destdir |
| `-j jobs` | parallel jobs, default the number of CPUs |
| `-M objdir` | object directory, default `obj/<host>-<target>` |
| `-m target` | target triple or alias, default the host |
| `-n` | show what would be done |
| `-p root` | install root, default `$HOME/.local/mkfb` |
| `-U` | also write a METALOG with FreeBSD's ownership |
| `-V var=value`, `-Z var` | set or unset a make variable |

Operations run in the order given: `tools`, `stage`, `build[=group]`,
`install[=group]`, `tests[=group]`, `test[=group]`, `check-patches`,
`bmake-tests`, `makewrapper`, `show-params`, `list-targets`,
`list-groups`. The default group is `coreutils`.

Targets are compiler triples with short aliases (`x86_64-linux-gnu`,
alias `linux-amd64`; `aarch64-apple-darwin`, alias `darwin-arm64`
and `macos-arm64`; and the other two combinations). Each gives
FreeBSD's `MACHINE` and `MACHINE_ARCH`. Cross builds are refused for
now (roadmap step 23).

The object directory holds:

| Path | Contents |
|---|---|
| `tools/` | bmake, the wrapper `bmake-<target>`, FreeBSD's `install`, `mtree`, `yacc` |
| `stage/` | headers and static libraries the programs build against |
| `o/` | `MAKEOBJDIRPREFIX`: the objects of every directory |
| `logs/<group>/` | one log per directory, `results`, test results |
| `testroot/` | ATF and the installed tests |

## bmake

bmake 20251111 from FreeBSD's `contrib/bmake`, configured by its
`boot-strap` script with FreeBSD's `share/mk` as the default system
path, the target's `MACHINE` and `MACHINE_ARCH`, and without filemon,
as `tools/build/make.py` does. `boot-strap`'s build and install steps
always run bmake's unit tests, and on macOS the `export` test fails
only because the system adds `__CF_USER_TEXT_ENCODING` to every
process's environment. So `build.sh` runs `boot-strap op=configure`
and `make-bootstrap.sh` and copies the program; `build.sh
bmake-tests` runs the unit tests separately. The same version runs on
both hosts (roadmap step 11), and neither host's own bmake is used.

The wrapper `tools/bin/bmake-<target>` is a sh script that runs bmake
with a fixed environment: `MAKEFLAGS=-m mk -m share/mk`, `MACHINE`,
`MACHINE_ARCH`, `MAKEOBJDIRPREFIX`, `MK_AUTO_OBJ=yes`, `SRCCONF`,
`__MAKE_CONF=/dev/null` and the project's `MKFB_*` variables. It can
be run by hand in any FreeBSD directory.

## Hooking into share/mk

FreeBSD's `tools/build/mk` shows the way: a directory ahead of
`share/mk` in bmake's search path with its own `bsd.prog.mk` and
`bsd.lib.mk`, which include FreeBSD's and add settings before and
after. mkfreebase's `mk/` does the same, without `BOOTSTRAPPING`:

- `mk/bsd.prog.mk`, `mk/bsd.lib.mk`: include `mkfb.pre.mk`,
  FreeBSD's file, then `mkfb.post.mk`. `bsd.lib.mk` sets `NO_PIC`:
  FreeBSD's libraries are built static only, into the stage, and are
  never installed.
- `mk/mkfb.pre.mk`: no shared libraries, no PIE, no debug files; the
  stage as `LIBDESTDIR`; group 0 for FreeBSD's `wheel` on Linux; the
  library mapping of `mk/mkfb.libs.mk`.
- `mk/mkfb.libs.mk`: `src.libnames.mk` assigns `DPADD_*` and
  `LDADD_*` with `?=`, so they can be set first. Libraries the host
  has (bz2, crypt, crypto, edit, lzma, m, magic, ncursesw, pthread,
  termcapw, tinfow, z, zstd) map to the host's (decided 2026-12-19,
  revisit if one does not work); libutil and the Casper libraries map
  to nothing, as libmkfb covers them.
- `mk/mkfb.post.mk`: the include path, the compatibility library on
  the link line, the host's archiver, and a check that no installed
  program is built against FreeBSD's kernel or libc headers (the same
  rule as FreeBSD's `Makefile.boot`).
- `mk/mkfb.post.mk` also holds the few per-directory settings: a
  warning that is not an error for nmtree, and zeroed local
  variables for xinstall, which reads one uninitialized (see
  `notes/coreutils-review.md`).
- `mk/src.conf`: FreeBSD's build options for other systems
  (`WITH_INSTALL_AS_USER`, `WITHOUT_TESTS` unless tests are built,
  `WITHOUT_AUDIT`, `WITHOUT_MACHDEP_OPTIMIZATIONS` and others), and
  the options that follow from the feature tests,
  `stage/src.conf.host` (now `WITHOUT_OPENSSL` where the OpenSSL
  headers are missing).

The include path of a program, first to last:

1. `compat/override/<dir>`, when it exists, for one directory only;
2. the program's own flags;
3. `-I${.CURDIR}` when the directory has patches;
4. `compat/include/<os>` (`linux` or `darwin`);
5. `compat/include/common`;
6. the stage, `stage/usr/include`;
7. FreeBSD's cross-build headers, `tools/build/cross-build/include/
   <os>` and `common`;
8. the host's headers.

`tools/build` itself (libegacy) is built as FreeBSD builds it, with
only the cross-build headers: it comes before the feature tests, and
its functions use the host's types.

## Build tools

FreeBSD's `install(1)` (with libmd), `mtree(8)` (NetBSD's, as
`usr.sbin/nmtree`, with libnetbsd) and `yacc(1)` (byacc) are built
first and used by the build, as FreeBSD's bootstrap does. The host's
`install` differs between systems; mtree creates FreeBSD's
directories from `etc/mtree/BSD.*.dist` (flags `-deUW`, as FreeBSD's
`_worldtmp`), which needs no root; macOS's `yacc` is bison and needs
Xcode.

## The compatibility layer

What a program needs that the host lacks comes from three places,
tried in this order of preference:

1. **FreeBSD's own sources, compiled unchanged into libmkfb** through
   `.PATH`: `fts.c`, `getbsize.c`, `strverscmp.c` (macOS),
   `check_utility_compat.c`, `humanize_number.c`, `_secure_path.c`,
   `login_cap.c`, `login_class.c`,
   `contrib/libc-pwcache/pwcache.c`, and on Linux `dirname.c`,
   `basename.c` and `stdio/mktemp.c`. Headers of
   FreeBSD's that the programs need (`fts.h`, `login_cap.h`) are
   included from the FreeBSD tree by relative path, so that no other
   header of those directories comes into the include path.
   FreeBSD's libc-internal headers for these sources
   (`namespace.h`, `un-namespace.h`, `block_abi.h`, a `dirent.h`
   with `d_namlen`) are in `compat/override/compat`.
2. **Headers in `compat/include`** that include the host's header
   with `#include_next` and add what FreeBSD's has: constants,
   declarations, and renames of a host function to libmkfb's where
   the behaviour must differ (`statfs`, `getpwnam`, `sysctl`,
   `strftime`, `ioctl` for `FIODTYPE`, the `*at` calls for
   `RESOLVE_BENEATH`). Each such rename comes after the host's
   declarations.
3. **libmkfb's own functions** (`compat/*.c`), each guarded by a
   feature test so that it is compiled only where the host lacks the
   function.

`compat/configure.sh` runs the feature tests in `compat/tests.sh`
with the target compiler (a sh script, decided 2026-12-19) and writes
`stage/usr/include/mkfb_config.h` with `MKFB_HAVE_*` macros.

What libmkfb covers, by host:

| Interface | Linux | macOS | How |
|---|---|---|---|
| `struct statfs`, `statfs`, `getmntinfo`, `getfsstat` | yes | native | `/proc/self/mountinfo` and `statvfs`; mounts found by path |
| `vfs.conflist`, `getvfsbyname` | yes | yes | `/proc/filesystems`; mounted types on macOS |
| `struct passwd` with `pw_class` and others | yes | native | host structure renamed while its header is read |
| `pwcache` for that structure | yes | yes | FreeBSD's source |
| `sysctl` for uname and others | yes | native | `uname(2)`, `sysconf(3)` |
| `sys_signame`, `sig2str`, `str2sig` | yes | yes | FreeBSD's upper-case names |
| `SIGINFO` | as `SIGPWR` | native | Linux's own alias on alpha and sparc |
| `procctl` reaper requests | `PR_SET_CHILD_SUBREAPER` | descendants only | `/proc`, `proc_listchildpids` |
| `cpuset_getaffinity` | `sched_getaffinity` | online CPUs | |
| `FIODTYPE` | device numbers | native, mapped | |
| `O_RESOLVE_BENEATH`, `AT_RESOLVE_BENEATH` | `openat2` | native | |
| `O_SEARCH` | `O_PATH` | native | |
| `chflags` family | clear only | `chflagsat` | |
| `st_birthtim` | `st_ctim` (see below) | `st_birthtimespec` | |
| `st_flags`, `st_gen` | spare members, always 0 | native | |
| `fts` | FreeBSD's | FreeBSD's | |
| `login_cap`, login classes | FreeBSD's | FreeBSD's | |
| `nl_langinfo(D_MD_ORDER)` | from `D_FMT` | native | |
| `strftime` `%+`, `%v` | yes | native | |
| `nextwctype`, `iswrune` | yes | native | |
| `devname`, `fdevname_r` | search of `/dev` | `fdevname_r` | |
| `copy_file_range` | keeps holes | yes, keeps holes | `SEEK_DATA` and `SEEK_HOLE`; read and write on macOS |
| `pipe2` | native | yes | pipe and fcntl |
| wide stdio on byte streams | yes | native | `getwc`, `putwchar` and the rest over the byte functions |
| `dirname`, `basename`, `mkstemp` family | FreeBSD's | native | FreeBSD's sources |
| `check_utility_compat` | FreeBSD's | FreeBSD's | the cross-build stub returns 1 |
| `kqueue` | a descriptor; `kevent` fails | native | tail polls once a second, as on NFS |
| MAC labels, ACLs, `undelete`, `rtprio` | fail | fail | as FreeBSD without them |
| terminal modes for stty | no bits | `VERASE2` | |

Casper: FreeBSD 15.2 has no `WITHOUT_CASPER` option any more, but
its Casper headers keep inline fallbacks for builds without
`WITH_CASPER`. `mkfb.post.mk` undefines `WITH_CASPER` after the
program's own flags; the programs behave the same, without the
sandbox. Capsicum calls come from libegacy's stubs.

## Patches

`patches/<dir>/<file>.patch` changes one FreeBSD file. Each patch
starts with a description: which file, why nothing else works. The
FreeBSD tree is never changed: before a directory is built,
`build.sh` writes the patched copy of the file into the directory's
object directory, where bmake finds a source before the one in the
source directory, and adds `-I${.CURDIR}` for the file's own headers.
A copy is made again when the patch or the original is newer.
`build.sh check-patches` checks that every patch applies.

The patches at the end of Phase 4:

| File | Reason |
|---|---|
| `bin/cat/cat.c` | clears `fp->_mbstate`, a member of FreeBSD's `FILE` only |
| `usr.bin/tee/tee.c` | sets `sun_len`, a member the BSDs only have; the length goes to `connect(2)` instead |
| `usr.bin/tr/str.c` | fills a `wint_t` array through an `int *`; `wint_t` is unsigned in the GNU C library |

## Installing

The install root is `$HOME/.local/mkfb` by default, `-p` for another;
inside it, FreeBSD's layout, made from `etc/mtree/BSD.root.dist` and
`BSD.usr.dist`. Without root, files belong to the user
(`WITH_INSTALL_AS_USER`); with `-U` a METALOG records FreeBSD's
ownership and modes for packagers (`NO_ROOT`, FreeBSD's own
mechanism). As root the files get FreeBSD's ownership, with group 0
for FreeBSD's `wheel` on Linux. Only programs that built are
installed.

Paths compiled into the programs: `MKFB_ROOT` is passed to every
compilation. `compat/include/common/paths.h` points FreeBSD's paths to
its own programs (`_PATH_CP` and `_PATH_RM`, which mv runs) into the
install root; paths of the host's system (the shell, devices) stay
the host's. Others will follow as groups need them.

## Tests

`build.sh tests` builds FreeBSD's ATF (libatf-c and libatf-c++ into
the stage, atf-sh and atf-check into the test root) and each
program's `tests` directory with `MK_TESTS`, and installs the tests
below `testroot/usr/tests` as FreeBSD installs them below
`/usr/tests`. `build.sh test` runs `scripts/tests.sh`, which reads
each Kyuafile and runs the programs as Kyua would: each ATF test case
in a directory of its own, with a clean environment, the install root
first in `PATH`, no locale variables (the C locale, unless the test
sets one) and `TZ=UTC`, a time limit with FreeBSD's timeout, and the
case's cleanup afterwards. Cases that require root
or missing programs are skipped. Kyua itself (C++, Lua and SQLite) is
not built.

## Known differences from FreeBSD

What the programs do differently from FreeBSD's, and why:

- **Birth time on Linux:** `st_birthtim` is the inode change time
  until libmkfb reads the birth time with `statx(2)`; `ls -U` sorts by
  it and `stat` shows it.
- **ACLs:** no ACLs are copied on either host (FreeBSD's programs see
  no ACL support in `pathconf`). Linux's POSIX.1e ACLs and macOS's
  extended ACLs can be added later.
- **SIGINFO on Linux** is `SIGPWR`; no terminal sends it, so `^T`
  does not show progress.
- **Locale data** is the host's: `date` in `en_US.UTF-8` on Fedora
  uses the GNU C library's 12-hour format, where FreeBSD's locale has
  24 hours. In the C locale the output is FreeBSD's.
- **timeout on macOS:** descendants whose parent exits go to launchd
  and are out of reach (no subreaper).
- **factor** without OpenSSL headers (stock macOS) is built as FreeBSD
  builds it `WITHOUT_OPENSSL`, without numbers beyond 64 bits.
- **dd** on macOS has no direct I/O (`O_DIRECT`); the data are the
  same.
- **stty on Linux** does not build: FreeBSD's separate CTS and RTS
  flow control bits have no faithful mapping to Linux's one
  `CRTSCTS` (see "Open questions" in `CONSIDERATIONS.md`).
- **id -A** is missing (`WITHOUT_AUDIT`); **id -M** and **id -c**
  fail as on FreeBSD without MAC or login classes.
- **uptime** is missing from the coreutils group: `usr.bin/w`
  installs it and moves to the process tools group.
