# The build infrastructure

The design of roadmap step 6, as built in Phases 1 to 4 (2026-12-19).
`notes/decisions.md` records the decisions in short, under "Build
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
`install[=group]`, `tests[=group]`, `test[=group]`,
`notices[=group]`, `manifest[=group]`, `version`, `check-patches`,
`bmake-tests`, `makewrapper`, `show-params`, `list-targets`,
`list-groups`. The default group is `coreutils`.

A group is a file in `groups/`: one FreeBSD directory per line, in
the order they are built, with comments after `#`. A second word on
a line names a FreeBSD build option the directory needs, as
`usr.sbin/uefisign OPENSSL`: where the feature tests turn the option
off (`WITHOUT_OPENSSL` without OpenSSL's headers, on a stock Mac),
the directory is left out of the build, the install and the tests.

Every operation runs, also after one that failed: a group is
installed and tested without the directories that did not build. The
exit status is 1 when a directory did not build, a test program did
not build or a test case failed or was broken (`scripts/tests.sh`
exits as Kyua does), and 0 otherwise. A failure of the build's own
steps (bmake, the stage, a build tool) stops `build.sh` at once.

The source tree, the object directory, the install root and `-D`'s
directory must not have white space in their names: they go into
`MAKEFLAGS`, compiler options and FreeBSD's make files, which split
them there. `build.sh` refuses such a path.

Targets are compiler triples with short aliases (`x86_64-linux-gnu`,
alias `linux-amd64`; `aarch64-apple-darwin`, alias `darwin-arm64`
and `macos-arm64`; and the other two combinations). Each gives
FreeBSD's `MACHINE` and `MACHINE_ARCH`.

A cross build (`-m` naming another CPU on the same system) needs a
cross compiler that is already installed, named by `CC` and `CXX`,
and a `strip` that reads the target's objects (`STRIP`; `llvm-strip`
or `eu-strip` is found by default). The host's own compilers for the
build tools are `HOST_CC` and `HOST_CXX` (default `cc` and `c++`).
`build.sh` then:

- builds the tools for the host, by running itself without `-m` in
  `host/` below the object directory: bmake, install, mtree, yacc,
  m4, lex, sh and the other build tools;
- stages libmd and libnetbsd for the target;
- builds the libraries and programs for the target with the host's
  tools;
- builds, for the host, the helpers a directory runs while it builds
  (its `build-tools` target: sh's `mknodes` and `mksyntax`, tcsh's
  generators, ncurses' table makers), through a second wrapper,
  `bmake-helpers`, that sets the host's compilers and stage.

A cross build installs like a native one (`install`, `-D`, `-U`);
its tests are refused, as the programs cannot run on the build host.
A cross build to another system (Linux to macOS or back) is still
refused. The cross compiler used for the tests of this design is
clang with lld and a sysroot of the target's distribution, for
example:

    SR=/path/to/aarch64-sysroot
    CC="clang --target=aarch64-redhat-linux --sysroot=$SR -fuse-ld=lld" \
    CXX="clang++ --target=aarch64-redhat-linux --sysroot=$SR -fuse-ld=lld" \
    ./build.sh -m linux-arm64 -p /opt/mkfb tools build install

The object directory holds:

| Path | Contents |
|---|---|
| `tools/` | bmake, the wrapper `bmake-<target>`, FreeBSD's `install`, `mtree`, `yacc`, `mktemp`, `gencat` |
| `stage/` | headers and static libraries the programs build against |
| `o/` | `MAKEOBJDIRPREFIX`: the objects of every directory |
| `logs/<group>/` | one log per directory, `results`, test results |
| `testroot/` | ATF, the test tools and the installed tests |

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
  never installed. The exceptions are the libraries in build.sh's
  `shared_libs` (`MKFB_SHARED_LIBS`), which programs load at run
  time (`lib/libstdbuf`): they are built shared as well and
  installed below the install root, compiled like `tools/build`
  with FreeBSD's cross-build headers only, since libmkfb's renamed
  functions are not in the host programs they are loaded into. On
  macOS `mk/darwin-shlib-ld.sh` turns bsd.lib.mk's GNU ld options
  into Apple's.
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
  `WITHOUT_MACHDEP_OPTIMIZATIONS` and others), and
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
`usr.sbin/nmtree`, with libnetbsd), `yacc(1)` (byacc), `mktemp(1)`,
`gencat(1)`, `sed(1)` and `jot(1)` are built first and used by the
build, as FreeBSD's bootstrap does. The host's `install` differs between
systems; mtree creates FreeBSD's directories from `etc/mtree/BSD.*.dist`
(flags `-deUW`, as FreeBSD's `_worldtmp`), which needs no root; macOS's
`yacc` is bison and needs Xcode; sh's Makefile runs `mktemp -t`, which
GNU mktemp reads differently; glibc's `gencat` rejects bc's UTF-8
catalogs; share/mk's `tap.test.mk` runs sed without a script, which GNU
sed refuses; mkimg's tests make their data with jot.

FreeBSD's `m4(1)`, `lex(1)`, `sh(1)` and `awk(1)` are build tools
too: Debian and Alpine install no m4 or lex by default, and m4, lex
and dma run them while they build; ncurses' generator scripts rely
on FreeBSD's sh, which Debian's dash and Alpine's BusyBox sh run
differently; getconf's generator scripts need more than BusyBox's
awk accepts.
`cap_mkdb(1)`, `strfile(8)` and `services_mkdb(8)` are built as build
tools because a directory runs them on its data while it builds
(termcap and login.conf, the fortune files, the services database),
which in a cross build needs the host's copy. A change to `compat/`,
`mk/` or `patches/` rebuilds every build tool.

FreeBSD libraries that a host may lack are built into the stage when
the feature tests do not find them: libedit (with `filecomplete.h`
and `fn_complete2`, which sh uses and which macOS's libedit and the
portable libedit lack) and libbz2 (grep; Fedora without
bzip2-devel). The stage's libedit is linked with the host's terminal
library.

## The compatibility layer

What a program needs that the host lacks comes from three places,
tried in this order of preference:

1. **FreeBSD's own sources, compiled unchanged into libmkfb** through
   `.PATH`: `fts.c`, `getbsize.c`, `strverscmp.c` (macOS),
   `check_utility_compat.c`, `humanize_number.c`, `_secure_path.c`,
   `login_cap.c`, `login_class.c`,
   `contrib/libc-pwcache/pwcache.c`, the regex library
   (`lib/libc/regex`, on every host, so that regular expressions are
   FreeBSD's), `qsort.c` built as `qsort_s`, and on Linux
   `dirname.c`, `basename.c` and `stdio/mktemp.c`. Headers of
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
`stage/usr/include/mkfb_config.h` with `MKFB_HAVE_*` macros. It
replaces the header only when its contents change, since every
source that includes it depends on it.

**`wint_t` on Linux:** FreeBSD's `wint_t` is `int`, glibc's
`unsigned int`. FreeBSD's code compares `wint_t` values with negative
constants; in the regex engine, `NONCHAR(c)` is `(c) <= OUT` with
`OUT` below zero, which with an unsigned `wint_t` is true for every
character, so that no bracket expression matched (sort's `-k`, expr,
split's patterns). `mkfb.post.mk` compiles C with FreeBSD's type
(`-D__WINT_TYPE__=int`, and `WINT_MAX` and `WINT_MIN` to match);
glibc takes the type from that macro, and size and calling
convention do not change.

**Flags that must come first** (the per-directory override
directories) go into `STATIC_CFLAGS`, which share/mk's compile rule
puts before `CFLAGS` and which FreeBSD leaves unset. Prepending to
`CFLAGS` with `:=` expanded share/mk's per-target parts of `CFLAGS`
too early and lost the compiler's dependency files (`-MD`) in those
directories.

What libmkfb covers, by host:

| Interface | Linux | macOS | How |
|---|---|---|---|
| `struct statfs`, `statfs`, `getmntinfo`, `getfsstat` | yes | native | `/proc/self/mountinfo` and `statvfs`; mounts found by path |
| `vfs.conflist`, `getvfsbyname` | yes | yes | `/proc/filesystems`; mounted types on macOS; the number of mounts as the reference count |
| `struct passwd` with `pw_class` and others | yes | native | host structure renamed while its header is read |
| `pwcache` for that structure | yes | yes | FreeBSD's source |
| `sysctl` for uname and others | yes | native; `hw.machine_arch` from `hw.machine` | `uname(2)`, `sysconf(3)` |
| `sys_signame`, `sig2str`, `str2sig` | yes | yes | FreeBSD's upper-case names |
| `strsignal` | FreeBSD's descriptions | FreeBSD's descriptions | glibc has other words for some; Apple's adds the number |
| `SIGINFO` | as `SIGPWR` | native | Linux's own alias on alpha and sparc |
| `procctl` reaper requests | `PR_SET_CHILD_SUBREAPER` | descendants only | `/proc`, `proc_listchildpids` |
| `cpuset_getaffinity` | `sched_getaffinity` | online CPUs | |
| `FIODTYPE` | device numbers | native, mapped | |
| `O_RESOLVE_BENEATH`, `AT_RESOLVE_BENEATH` | `openat2` | native | |
| `O_SEARCH` | `O_PATH`; `fchmod`, `fchown`, `futimens`, `fchflags` work on it | native | `/proc/self/fd`, `AT_EMPTY_PATH` |
| `open` of a socket | `EOPNOTSUPP` | native | Linux gives `ENXIO` |
| `wint_t` | signed, as FreeBSD's | native (signed) | `__WINT_TYPE__` for C |
| `OFF_MAX`, `OFF_MIN` | `INT64_MAX`, `INT64_MIN` | same | the cross-build header has `UINT64_MAX` |
| `chflags` family | `nodump`, `schg`, `sappnd` | `chflagsat` | `FS_IOC_SETFLAGS` |
| `struct stat` with `st_birthtim`, `st_flags` | yes | native | `statx(2)`; struct renamed |
| `struct dirent` with `d_namlen` | yes | native | struct renamed |
| `strerror`, `perror`, err(3) and warn(3) | FreeBSD's messages | FreeBSD's messages | table generated from FreeBSD's `errlst.c` |
| `extattr_*` | `user.`, `trusted.` | user namespace | the host's xattr calls |
| `funopen`, `fropen`, `fwopen` | `fopencookie` | native | |
| `qsort_s` | FreeBSD's | FreeBSD's | |
| `tcsetsid` | `TIOCSCTTY` | `TIOCSCTTY` | as FreeBSD's libc |
| `ppoll` | native | yes, not atomic | mask, `poll`, mask |
| `getpwent_r` | native | yes | over `getpwent` |
| `timespecsub` and the other timespec macros, `CLOCK_UPTIME` | yes | yes | |
| `O_VERIFY`, `ALIGN` | yes | `O_VERIFY` | no veriexec: 0 |
| `fts` | FreeBSD's | FreeBSD's | |
| `login_cap`, login classes | FreeBSD's | FreeBSD's | |
| `nl_langinfo(D_MD_ORDER)` | from `D_FMT` | native | |
| `strftime` `%+`, `%v` | yes | native | |
| `nextwctype`, `iswrune` | yes | native | |
| `devname`, `fdevname_r` | search of `/dev` | `fdevname_r` | |
| `copy_file_range` | keeps holes; copies between file systems and from files of size 0 that have data (`/proc`) | yes, keeps holes | `SEEK_DATA` and `SEEK_HOLE`; read and write on macOS, where Linux's fails with `EXDEV`, and for a file whose size is 0 |
| `strtol`, `strtoul`, `strtoll`, `strtoull`, `strtoimax`, `strtoumax` | `EINVAL` when the string has no number, as FreeBSD's | native | wrappers; C only |
| `NL_TEXTMAX` and the other `NL_` limits | FreeBSD's values | FreeBSD's values | glibc's `NL_TEXTMAX` is `INT_MAX`; nl has a buffer of that size on the stack |
| `setutxdb` | yes | yes | opens the file, as FreeBSD's; the host's `utmpxname` |
| `getaudit`, `getaudit_addr`, `getauid` | fail with `ENOSYS` | native | Linux has no BSM audit |
| `pipe2` | native | yes | pipe and fcntl |
| wide stdio on byte streams | yes | native | `getwc`, `putwchar` and the rest over the byte functions |
| `dirname`, `basename`, `mkstemp` family | FreeBSD's | native | FreeBSD's sources |
| `check_utility_compat` | FreeBSD's | FreeBSD's | the cross-build stub returns 1 |
| `kqueue` | `EVFILT_READ`, `EVFILT_WRITE`, `EVFILT_VNODE` | native | epoll and inotify |
| MAC labels, ACLs, `undelete`, `rtprio` | fail | fail | as FreeBSD without them |
| terminal modes for stty | `CCTS_OFLOW` and `CRTS_IFLOW` folded into `CRTSCTS` | `VERASE2` | |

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

Two additions serve the paths of FreeBSD's own files (Phase 6):

- In a patched file, `@MKFB_ROOT@` is replaced with the install root,
  which is empty for `/`. A patch that moves a path below the install
  root therefore leaves the file as FreeBSD has it when the root is
  `/`.
- A C source reads a header named in quotes (`#include
  "pathnames.h"`) from its own directory before any `-I` directory,
  so no compatibility header can stand in for it, and a patched copy
  in the object directory is not seen by a source in the FreeBSD
  tree. When a directory has a patched header, `build.sh` also copies
  the directory's other `.c` and `.h` files unchanged into the object
  directory, where bmake finds them first. The notices file lists
  such copies, and the patched files, as the FreeBSD files they come
  from.

A patch may also change a file that the directory reaches through
`.PATH`, in another FreeBSD directory (tftp builds tftpd's sources
from `libexec/tftpd`): the patch is under the directory that builds
it, and its `--- a/` line names the original, which the notices file
lists. A directory that builds its subdirectories (`usr.sbin/cron`,
`usr.sbin/lpr`) has their patches below its own:
`patches/usr.sbin/cron/cron/pathnames.h.patch` is applied in
`usr.sbin/cron/cron`.

The patches (2026-12-21), 53 in all, applied in 67 directories: the
thirteen directories that build OpenSSH share one patch of its
`config.h`, and cpio's tests share cpio's, through symbolic links.
Paths of FreeBSD's own files below the install root (Phase 6):

| File | Path |
|---|---|
| `bin/freebsd-version/freebsd-version.sh.in` | the kernel's release from `uname -r`, not sysctl(8) |
| `usr.bin/caesar/rot13.sh` | `/usr/bin/caesar` |
| `usr.bin/calendar/pathnames.h` | the system calendars |
| `usr.bin/diff/pr.c` | `/usr/bin/pr`, which `diff -l` runs |
| `usr.bin/fortune/fortune/pathnames.h` | the fortune files |
| `usr.bin/locate/locate/pathnames.h` | the default database |
| `usr.bin/locate/locate/updatedb.sh`, `mklocatedb.sh`, `concatdb.sh` | locate's configuration, helpers and database, and its `bin` directories first in `PATH` |
| `usr.bin/look/pathnames.h` | the words file |
| `usr.bin/mail/pathnames.h` | the help and start-up files, ex and less |
| `usr.bin/man/man.sh` | the manual, `man.conf` and the programs man runs; the machine from uname(1) |
| `usr.bin/sdiff/sdiff.c` | `/usr/bin/diff` |
| `usr.bin/units/units.c` | the unit definitions |
| `usr.bin/at/atrun` | atrun in the cron.d entry |
| `libexec/fingerd/pathnames.h` | `/usr/bin/finger` |
| `usr.sbin/cron/cron/pathnames.h` | cron's pid file and the system crontabs (the spool, `CRONDIR`, comes from `mk/mkfb.post.mk`) |
| `usr.sbin/cron/crontab/crontab.c` | the system crontab, which crontab will not install |
| `usr.sbin/inetd/pathnames.h` | `inetd.conf` and the pid file |
| `usr.sbin/lpr/common_source/pathnames.h` | the spool, lock, socket, printcap, hosts.lpd, pr and chkprintcap |
| `usr.sbin/newsyslog/pathnames.h` | `newsyslog.conf`, and FreeBSD's gzip, bzip2, xz and zstd |
| `libexec/dma/dmagent/dma.c` | dma's aliases file and spool directory |
| `usr.sbin/mailwrapper/pathnames.h` | `mailer.conf` and the default mail transfer agent |
| `usr.sbin/mailwrapper/mailer.conf` | dma, which `mailer.conf` names |
| `lib/ncurses/tinfo/ncurses_cfg.h` | FreeBSD's termcap file; the host's terminfo directories are not read |

Interfaces the hosts lack, or bugs that FreeBSD's C library hides:

| File | Reason |
|---|---|
| `bin/cat/cat.c` | clears `fp->_mbstate`, a member of FreeBSD's `FILE` only |
| `usr.bin/tee/tee.c` | sets `sun_len`, a member the BSDs only have; the length goes to `connect(2)` instead |
| `lib/libfetch/ftp.c`, `usr.bin/logger/logger.c`, `usr.bin/tftp/main.c`, `libexec/tftpd/tftp-io.c`, `tftp-utils.c` (for tftp and for tftpd), `libexec/tftpd/tftpd.c` | the address length of `sin_len` and `ss_len`, which Linux lacks |
| `usr.bin/talk/ctl.c`, `get_iface.c`, `look_up.c`, `libexec/talkd/talkd.c` | set `sin_len` and `sa_len`, which Linux lacks, only where they exist |
| `usr.sbin/inetd/inetd.c`, `usr.sbin/lpr/lpd/lpd.c` | the address length from the address family where `sa_len`, `ss_len`, `sin_len` and `sun_len` are missing |
| `usr.sbin/cron/cron/do_command.c` | declares `environ` as `char *`, which conflicts with glibc's declaration |
| `usr.bin/cut/cut.c` | `cut -b -n` gives `getline(3)` and `free(3)` a pointer it has moved; FreeBSD's allocator lets that pass, glibc's aborts |
| `usr.bin/jot/jot.c` | builds a format with the precision -1, which FreeBSD's printf(3) reads as none |
| `sbin/rcorder/rcorder.c` | reads an uninitialized member that FreeBSD's malloc(3) returns zeroed |
| `usr.bin/w/w.c`, `usr.bin/telnet/commands.c` | the address length from `sa_len`, which Linux lacks |
| `bin/pkill/pkill.c` | pid files with Linux's process IDs, which go above FreeBSD's `PID_MAX` |
| `usr.bin/passwd/passwd.c` | FreeBSD's `pw_fields`, by which passwd tells local users from NIS users; the host's PAM modules change the password wherever it is kept |
| `usr.bin/cpio/cmdline.c` | cpio's own `struct option`, which clashes with `<getopt.h>`'s; the cross-build `<unistd.h>` includes it |
| `secure/lib/libssh/config.h` | OpenSSH's configuration, generated for FreeBSD, ends by including `mkfb_openssh.h`, which turns off what the host lacks |
| `usr.sbin/nmtree/mtree.h` | FreeBSD's digest key names (`sha256digest`), which the header chooses by `__FreeBSD__` |
| `usr.bin/xargs/xargs.c` | the child reports a failed exec through a variable it shares with the parent after `vfork(2)`; macOS's `vfork` shares no memory, so the variable goes into a shared mapping |

Phase 4 also had a patch for `usr.bin/tr/str.c`, which fills a
`wint_t` array through an `int *`. Since C is compiled with FreeBSD's
signed `wint_t` on Linux (Phase 5), the types agree and the patch is
gone.

## Installing

The install root is `$HOME/.local/mkfb` by default, `-p` for another;
inside it, FreeBSD's layout, made from `etc/mtree/BSD.root.dist` and
`BSD.usr.dist`. Without root, files belong to the user
(`WITH_INSTALL_AS_USER`); with `-U` a METALOG records FreeBSD's
ownership and modes for packagers (`NO_ROOT`, FreeBSD's own
mechanism, for which `build.sh` turns `INSTALL_AS_USER` off: until
2026-12-20 the METALOG recorded the installing user). As root the
files get FreeBSD's ownership, with group 0 for FreeBSD's `wheel` on
Linux; `mk/src.conf` sets the groups, because share/mk reads it
before it sets its defaults, also in the Makefiles that include
`src.opts.mk` first. Only programs that built are installed.

Paths compiled into the programs: `MKFB_ROOT`, the install root
without a trailing slash (empty for `/`), is passed to every
compilation. `compat/include/common/paths.h` points FreeBSD's paths to
its own programs (`_PATH_CP` and `_PATH_RM`, which mv runs) into the
install root; paths of the host's system (the shell, devices,
`/tmp`) stay the host's. A path in a program's own `pathnames.h` or
in a script needs a patch with `@MKFB_ROOT@` (see "Patches"); the
first are locate's.

The install creates FreeBSD's directories from
`etc/mtree/BSD.root.dist`, `BSD.usr.dist` and `BSD.var.dist`.
Configuration files (`CONFS`, such as `etc/locate.rc`), which FreeBSD
installs with `installconfig` and not with `install`, are installed
when they are missing, as on a new FreeBSD system; a file that exists,
perhaps changed by its user, is kept (`build.sh` says so). With `-U`,
for a packager's staging directory, they are all installed and
recorded in the METALOG. The directories that share/mk creates for a
group of files (`bsd.dirs.mk`) get FreeBSD's `root` and `wheel`
whatever `INSTALL_AS_USER` says; `mk/mkfb.post.mk` maps them as the
other owners are mapped. So are the owners a Makefile names for its
own files (dump's `dumpdates`, group `operator`; dma's configuration,
group `mail`), which share/mk leaves out of `INSTALL_AS_USER`; as
root on Linux, which has no group `operator`, group 0 stands for it.

The install also writes the group's notices file
(`build.sh notices`, `scripts/notices.sh`) to
`usr/share/doc/mkfreebase/<group>/NOTICES`. It is made from the
compiler's dependency files of the build being installed: every
source file and header compiled into the group's programs, the
compatibility library and libegacy, without the tests. The
libraries that the build stages on a host that lacks them (libedit,
libbz2, liblzma, libzstd, libcrypt) are read too, and so are the
object directories below a program's (`usr.sbin/lpr`,
`usr.sbin/cron`). For each the first comment with a copyright
notice is its notice; equal notices
are printed once with their files, after the acknowledgements that
licenses with an advertising clause require and the texts of
mkfreebase's `LICENSE` and FreeBSD's `COPYRIGHT`. The GPL's text is
added when a compiled file names it.

Manual pages are FreeBSD's mdoc pages, installed as FreeBSD installs
them (`usr/share/man/man1` and so on, gzip-compressed). Fedora's man
(man-db with groff) and macOS's read them through `MANPATH`.

## Tests

`build.sh tests` builds FreeBSD's ATF (libatf-c and libatf-c++ into
the stage, atf-sh and atf-check into the test root) and each
program's `tests` directory with `MK_TESTS`, and installs the tests
below `testroot/usr/tests` as FreeBSD installs them below
`/usr/tests`. It also builds the group `testtools` (FreeBSD's sh,
timeout, find, grep, sed, awk, jot, m4, cmp, xargs, bc, chflags,
mtree, primes) and installs it below the test root only (decided
2026-12-19), so that the tests call FreeBSD's programs and not the
host's.

The tests of every group but coreutils also call FreeBSD's coreutils
(stat, wc, tr, sort and the rest) and expect their output, so they are
run with the coreutils group installed below the same install root, as
GNU findutils' checks assume GNU coreutils; `build.sh test` warns when
it is not. Each release carries its own group only (decided 2026-12-20).
`build.sh test` runs `scripts/tests.sh`, which reads each Kyuafile,
and the Kyuafiles it includes (sh's, awk's and bmake's tests are in
subdirectories), and runs the programs as Kyua would: each ATF test
case in a directory of
its own, with a clean environment, the install root first in `PATH`, no
locale variables (the C locale, unless the test sets one) and `TZ=UTC`,
a time limit with FreeBSD's timeout, and the case's cleanup afterwards.
`PATH` has the install root, then the test root, then the host's
directories; ATF scripts run with FreeBSD's sh (`ATF_SHELL`), and so do
TAP and plain test scripts that start with `#!/bin/sh`. sh's own
tests test the installed sh (`bin.sh.test_shell`, which defaults to
`/bin/sh`, FreeBSD's sh on FreeBSD but the host's shell here). When a
case ends, what it left running is ended, as Kyua does: the case runs
under a wrapper that writes its exit status and then sends SIGTERM to
timeout(1), which passes it to all its descendants. On macOS, which
has no subreaper, processes whose parent has exited escape timeout(1);
`scripts/tests.sh` ends those that still use the case's directory, with
lsof(8), before it removes the directory; on NetBSD and OpenBSD, which
have no subreaper either, it finds them with fstat(1). The cases run
below `$TMPDIR`, or `/var/tmp` when it is not set: `/tmp` is tmpfs on
Fedora, where reading a hole through a shared mapping allocates it,
and FreeBSD's cmp maps the files it compares, which filled in the
sparse files of cp's tests. Cases that require root or missing
programs are skipped. Kyua itself (C++, Lua and SQLite) is not built.

FreeBSD's tests leave gaps: many programs have none, and none copies
between two file systems. The project's own cases fill them
(`tests/README`). Each is a sh script whose output, error output
and exit status were recorded on a FreeBSD system of the
submodule's release by `scripts/record-freebsd.sh`, and checked
into the repository next to it; `tests/FREEBSD` names the release.
After FreeBSD's tests, `build.sh test` runs the cases of the group's
programs with `scripts/compare.sh`, in the same environment as on
FreeBSD (FreeBSD's sh, the install root first in `PATH`, `TZ=UTC`,
the C locale, standard input from `/dev/null`), and adds a row per
case to the same results file, with the type `golden`. A case passes
when all three match the recording.

## Known differences from FreeBSD

What the programs do differently from FreeBSD's, and why:

- **Birth time on Linux** comes from `statx(2)`. On a file system
  that does not record it (`/proc`, some network file systems)
  `st_birthtim` is `{-1, 0}`, as FreeBSD reports an unknown birth
  time.
- **File flags on Linux:** only `nodump`, `schg` (immutable) and
  `sappnd` (append-only) exist; the other flags fail with
  `EOPNOTSUPP`. Setting `schg` and `sappnd` needs
  `CAP_LINUX_IMMUTABLE`.
- **ACLs** are left out of the first release (decided 2026-12-19): no
  ACLs are copied on either host (FreeBSD's programs see no ACL
  support in `pathconf`).
- **Extended attributes:** FreeBSD's user namespace is Linux's
  `user.` and its system namespace Linux's `trusted.`; macOS has one
  namespace, which is the user namespace, and an empty system
  namespace.
- **Error messages** are FreeBSD's on both hosts; an errno that
  FreeBSD lacks keeps the host's message.
- **SIGINFO on Linux** is `SIGPWR`; no terminal sends it, so `^T`
  does not show progress.
- **Locale data** is the host's: `date` in `en_US.UTF-8` on Fedora
  uses the GNU C library's 12-hour format, where FreeBSD's locale has
  24 hours. In the C locale the output is FreeBSD's.
- **timeout on macOS:** descendants whose parent exits go to launchd
  and are out of reach (no subreaper). The test runner's cleanup of
  what a case leaves running therefore reaches only processes whose
  parent is still alive.
- **factor** without OpenSSL headers (stock macOS) is built as FreeBSD
  builds it `WITHOUT_OPENSSL`, without numbers beyond 64 bits; with
  `-h` it then prints the number itself in lower case (`0xff`), where
  OpenSSL prints upper case (`0xFF`).
- **xargs -P on macOS:** the patched xargs sees a failed exec on
  macOS too, but macOS's `vfork(2)` does not hold the parent until
  the child has run, so with several commands at once a failure can
  be reported for the wrong one or lost.
- **dd** on macOS has no direct I/O (`O_DIRECT`); the data are the
  same.
- **stty on Linux:** Linux has one flag, `CRTSCTS`, for both
  directions of hardware flow control, where FreeBSD has `cctsoflow`
  and `crtsiflow`. Setting either sets both, and `stty -a` shows both
  when either is set.
- **tail -f on Linux** follows files with libmkfb's kqueue emulation
  on inotify and epoll; on a network file system inotify may miss
  changes made by other hosts, as kqueue does on FreeBSD's NFS
  client.
- **Manual pages:** FreeBSD's pages leave `.Os` empty for the
  formatter to fill in. FreeBSD's mandoc puts the system's name in
  the footer, and so does macOS's ("macOS 26.6"); groff on Fedora
  prints "GNU". FreeBSD's mandoc and man, in the editors group, put
  the host's name and release there, from uname(3).
- **locate** points to FreeBSD's weekly periodic script
  (`/etc/periodic/weekly/310.locate`) when its database is missing;
  periodic(8) is not ported. Run `<root>/usr/libexec/locate.updatedb`
  instead. Until the text tools group is installed, updatedb runs the
  host's `egrep`, which on Fedora prints a warning that it is
  obsolescent.
- **ppoll on macOS** is not atomic (see the table above); sh's
  `read -t` is its only user so far.
- **id -A** uses the host's BSM audit calls on macOS. On Linux it
  fails with ENOSYS, as on a FreeBSD kernel built without
  `options AUDIT`. FreeBSD's GENERIC kernel has audit, and there
  `id -A` fails with EPERM for a user who is not root. **id -M**
  and **id -c** fail as on FreeBSD without MAC or login classes.
- **uptime** is missing from the coreutils group: `usr.bin/w`
  installs it and moves to the process tools group.
- **stdbuf** preloads `libstdbuf` from the install root
  (`usr/lib/libstdbuf.so`), not from `/usr/lib`; the variables it
  sets for the command (`_STDBUF_O` and the others, `LD_PRELOAD`,
  `LD_32_PRELOAD`) are FreeBSD's otherwise. The library is loaded
  into the command, whatever program that is, so it uses the host's
  C library and not libmkfb: a message it prints with warn(3) ends
  in the host's error text (`stdbuf -o bogus` on Linux:
  "... for stdout: Success", on FreeBSD "Invalid argument"). On
  macOS the library is
  also put into `DYLD_INSERT_LIBRARIES`, which System Integrity
  Protection removes for Apple's own programs in `/bin` and
  `/usr/bin`: stdbuf does not change their buffering.
- **The order of the environment** is the host C library's: FreeBSD's
  `setenv(3)` puts a new variable first, glibc's and Apple's last (seen
  on both hosts), so `env -i A=1 B=2 env` lists the two in the other
  order (decided 2026-12-20, `notes/decisions.md`).
- **uname -i and uname -b** fail ("sysctlbyname: No such file or
  directory"): the kernel identification and build id are facts of
  FreeBSD's kernel (`kern.ident`, `kern.build_id`).
- **Signals:** `kill -l` and the messages that list the signals
  show the host's signals in the host's order; the names are
  FreeBSD's upper-case ones. Linux has no `EMT` and has `STKFLT`
  and `PWR` (which is also `INFO`).
- **Files of size 0 that have data** (Linux's `/proc`): the
  programs read them to the end, and cp, cat and install copy them.
  What a program takes from `st_size` is 0 (`ls -l`, `stat`,
  `du`).
- **File times on Linux** come from the kernel's clock tick, so
  files made within a few milliseconds can have the same time, and
  `find -newer` and `test -nt` see neither as newer; FreeBSD's
  file systems record the time of each change.
- **A directory's size and a symbolic link's mode** are the file
  system's: btrfs gives an empty directory the size 0, where
  `test -s` is false, and a Linux symbolic link is always
  `lrwxrwxrwx`.
- **Compressed images on Fedora:** mkimg's VMDK images with
  compressed grains (`vmdks`) and anything else that deflates with
  zlib hold other bytes than FreeBSD's: Fedora's zlib is zlib-ng,
  which compresses the same data differently. The images read the
  same. FreeBSD's tests compare the bytes and fail (20 cases).
- **Tests that name system paths:** xo's tests run `/usr/bin/xo`,
  and file's tests read `/usr/share/misc/magic`, the host's database
  where the host has one. The programs below the install root pass
  the same cases when run in their place (checked 2026-12-20).
- **Tests that need FreeBSD's kernel:** makefs's tests mount the
  images they make with mdconfig(8) and FreeBSD's file systems;
  tftp's run a server as root.
- **Kernel differences the tests show:** a write to a pipe whose
  reader exits part-way returns the bytes written on FreeBSD and
  raises `SIGPIPE` on Linux and macOS (tail's `broken_pipe`);
  symbolic links have no mode on Linux (chmod's `-h`, `-RH`, `-RP`)
  and mode 0777 in a METALOG (install's `metalog`); `touch -t
  196912312359.59` succeeds on both hosts, where FreeBSD's VFS
  refuses the time -1; Linux has no user-settable immutable flag
  (`uchg`) and neither host has `uarch`.

## Releases

A release is the source of one group (roadmap step 18):
`mkfreebase-<group>-<version>.tar.xz`, made by
`scripts/mkrelease.sh <group>` from the committed state (HEAD) of the
repository and of the submodule. It holds the build infrastructure,
the compatibility library and the patches, `NOTICES`, and the part of
the FreeBSD tree that the manifest `release/<group>.files` lists, at
the same path (`upstream/freebsd`), so that `build.sh` works the same
from a release and from git.

The manifest is made by `build.sh manifest=<group>`
(`scripts/release-files.sh`) after the group, its tests and the test
tools are built, on each target host; each run adds to it. It lists
`share/mk`, `contrib/bmake`, `tools/build`, `etc/mtree` and the
directories built, whole, and for every other file the build read
the files directly in its directory. The files the build read come
from six records:

- the compiler's dependency files, for every source and header
  compiled;
- the directories of `.PATH`, since the dependency files name a
  source found there without its directory;
- bmake's dependency graph (`-n -dg1 all`), for a source that a rule
  copies from elsewhere (`sys/libkern/explicit_bzero.c` on macOS);
- the commands of a dry run against an empty object tree, with the
  tests, for files named only in commands (gh-bc's manuals) or in a
  test's `TESTSRC` (`contrib/netbsd-tests`);
- bmake's `.MAKE.MAKEFILES`, for the make files read;
- the output of `bmake -n install`, for the files installed.

The dependency files must come from a complete build:
`release-files.sh` stops when a directory it lists has sources but
no dependency files in the object tree, as happened when the staged
libraries outlived a rebuild. For the same reason, a change to
`compat/`, `mk/` or `patches/`, or another install root (it is
compiled in), removes the objects, the stage and the build tools
(everything but bmake), which were all built with them.

The version is `build.sh version`: FreeBSD's version from
`sys/conf/newvers.sh` with the patch level and without a hyphen,
and the revision in `release/REVISION` when it is above 0
(`15.2`, `15.2p1`, `15.2_1`). The archive is reproducible with GNU
tar (names sorted, owner 0, every file with the time of the commit).
`CHECKSUM.SHA512-<name>` holds its SHA512 sum in the form of FreeBSD's
`CHECKSUM.SHA512` files; `scripts/sign-release.sh` makes detached
GnuPG signatures with the release signing key (roadmap step 20;
`release/signing-key.asc`, and "Release signing key" in
`notes/decisions.md`).

### Making a release

As the releases `coreutils-15.2` and `coreutils-15.2_1` were made.
Publishing is the owner's decision each time.

1. Set `release/REVISION` (0 for the first release of a FreeBSD
   version and patch level, then 1, 2 and so on) and commit
   everything; `mkrelease.sh` refuses a tree with uncommitted
   changes.
2. On each target host, from an empty object directory:
   `./build.sh build install tests test`, then
   `./build.sh manifest`. The manifest takes the sources of the
   group's own directories, so other groups may be built in the same
   object directory. To make the manifest afresh, delete
   `release/<group>.files` first; each host's run adds to the file,
   so carry the file from one host to the next, or join the hosts'
   files with `LC_ALL=C sort -u` below one copy of the header.
   Commit the manifest when it changed.
3. `sh scripts/mkrelease.sh <group>` on the workstation (GNU tar),
   after a build of that commit, which the notices file comes from.
   It writes the tarball and the checksum file to `obj/release`.
4. Test the tarballs alone on each host: unpack each outside the
   checkout and run `./build.sh -p <root> tools build install` in
   it, all into one root, on macOS with a plain `PATH`
   (`env -i HOME=$HOME PATH=/usr/bin:/bin:/usr/sbin:/sbin`); then run
   `./build.sh -p <root> tests test` in each. The tests of a group
   call programs of other groups (every group calls coreutils;
   zgrep runs archivers' zcat, and zdiff the diff of textutils), so
   they run with every group installed. The results must be those of
   the build from git. A file missing from the manifest shows here
   and nowhere else; a file that a Makefile reads with `!=` is one
   that `release-files.sh` has to be told about.
5. `sh scripts/sign-release.sh -u <fingerprint> <tarball>
   <checksum file>`, and check both signatures against a keyring
   that holds only `release/signing-key.asc`.
6. Tag the commit the tarball was made from, signed with the same
   key: `git tag -s -u <fingerprint> <group>-<version>`, and push
   the branch and the tag.
7. Create the release for that tag on GitHub with the four files
   (tarball, checksum file, two signatures). The GitHub CLI (`gh`,
   free software, MIT license) does it with `gh release create`;
   without it, GitHub's REST API does (`POST
   /repos/<owner>/<repo>/releases`, then one `POST` per file to the
   release's upload URL). Download the files again and verify them.
8. Record the release in `ROADMAP.md`.

A released tarball is never replaced. Fixes after a release go to
`main`, and reach users with the next revision (`15.2_1`).

## Test hosts

The Fedora workstation (x86_64) holds the working checkout. The
other hosts and containers get copies of it:

- An aarch64 machine running Fedora Asahi Remix (`<arm>` below,
  reached over ssh) has a copy at the same path below the home
  directory, without `.git`, `upstream` and `reference`, which it
  takes from its own checkout. A working tree is copied with
  `rsync -a --delete --exclude /obj --exclude /upstream --exclude
  /.git --exclude /reference/netbsd ./ <arm>:<path>/`. Its disk is
  small: one object directory and one install root at a time.
- Debian 13, Ubuntu 26.04 LTS, AlmaLinux 10 (for Red Hat Enterprise
  Linux 10) and Alpine 3.25 (musl) run as Podman containers on the
  workstation, from images with only the compilers and the
  development headers the build needs (the package lists are in
  "Building on Linux distributions" below). The checkout is mounted
  at its own path (`-v $PWD:$PWD --userns=keep-id`), and each
  container has its own object directory and install root below
  `obj/` (`obj/ctr-<name>-*`), so that the containers and the
  workstation never share an object directory. The images add the
  `en_US.UTF-8` locale, which some of the project's cases use.
- Cross builds for aarch64 are made on the workstation with clang,
  lld and a sysroot exported from an aarch64 Fedora container image
  (`podman build --arch arm64`, then `podman export`); the result is
  copied to `<arm>` and run there.

A MacBook (aarch64, `<mac>` below, reached over ssh) is the macOS
host. Its checkout takes the workstation's commits by a push over
ssh to a branch that it then merges (`git push
ssh://<mac>/<path> main:refs/heads/incoming`, then `git merge
--ff-only incoming` there), and it builds and tests with a plain
`PATH`.

A FreeBSD virtual machine on the workstation (`<vm>` below; amd64,
ZFS, reached over ssh, with doas) runs 15.2-RELEASE. Its login shell
is tcsh, so commands are sent to `sh` (`ssh <vm> sh -s`). It
records the outputs of the project's cases, checks facts about
FreeBSD's behaviour, and is the FreeBSD host of the build (roadmap
step 29).

The other BSD hosts are QEMU virtual machines run as the user, each
with its ssh port forwarded to the local machine and a copy of the
working tree made with rsync, as for `<arm>` but with `upstream`
included:

- On the workstation, with KVM: NetBSD 11.1 and OpenBSD 8.0 on
  amd64. Both need the rsync package; OpenBSD also needs the
  libiconv package (`notes/decisions.md`, "BSD host choices").
- On `<arm>`, with KVM, one at a time for want of memory: FreeBSD
  15.2, NetBSD 11.1 and OpenBSD 8.0 on arm64. FreeBSD and OpenBSD
  boot with the edk2 firmware of Fedora; NetBSD boots with QEMU's
  direct kernel boot (`notes/facts.md`, "Confirmed on 2026-12-22").
  NetBSD's arm64 image mounts its root with `noatime`, which makes
  touch(1)'s case fail; the root is mounted without it. OpenBSD's
  arm64 guest uses an emulated e1000 network card, as its virtio
  driver stops during the copy of the tree.

A round on these hosts runs in the foreground of the ssh session:
under nohup(1), or as an `&` job of a non-interactive shell, the
tests start with SIGINT and SIGQUIT ignored, and 8 of sh's cases
fail for that reason alone.

### Building on Linux distributions

What each distribution needs installed, besides a shell and the
usual base tools (all of them have a C and a C++ compiler package;
users, rs and dtc are C++):

| Distribution | Packages |
|---|---|
| Fedora | gcc gcc-c++ patch ncurses-devel openssl-devel libzstd-devel libxcrypt-devel zlib-ng-compat-devel (pam-devel for the PAM programs) |
| Debian, Ubuntu | gcc g++ libc6-dev patch libncurses-dev libssl-dev libzstd-dev libcrypt-dev zlib1g-dev xz-utils perl (netbase and locales for the tests) |
| AlmaLinux, RHEL | gcc gcc-c++ patch ncurses-devel openssl-devel libzstd-devel libxcrypt-devel zlib-ng-compat-devel diffutils findutils xz perl-interpreter procps-ng |
| Alpine | build-base linux-headers patch ncurses-dev openssl-dev zstd-dev zlib-dev xz perl |

perl is used only by the tests: share/mk's TAP test wrappers run it
(`/usr/bin/perl`); the perl tests of pax and growfs need Test::More
(perl-Test-Simple on Fedora and RHEL), and some of coreutils' need
`shasum` (perl-Digest-SHA). flex, bison and m4 are not needed, as
the build makes FreeBSD's own lex, yacc and m4.
