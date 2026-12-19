# FreeBSD's support for building on other hosts

Notes for roadmap step 2, 2026-12-19. Sources: `upstream/freebsd` at
tag `release/15.2.0`. Paths are relative to that tree unless they
start with `scripts/` or `notes/`. Run on the Fedora workstation
(Fedora 44, x86_64, GCC 16.2.1 as `cc`, clang and lld 22.1.8). Not
run on macOS; what is said about macOS comes from the sources and
from FreeBSD's CI configuration.

## 1. What was run

```
MAKEOBJDIRPREFIX=<objdir> ./tools/build/make.py --no-clean \
    --cross-bindir=/usr/bin TARGET=amd64 TARGET_ARCH=amd64 -j32 <stage>
```

with `<stage>` taken one at a time: `_worldtmp`, `_legacy`,
`_bootstrap-tools` (stages 1.1 and 1.2 of `buildworld`). All three
succeed; the bootstrap-tools stage takes about 30 seconds with 32
jobs. `scripts/survey-userland.sh` repeats this and then builds
every program directory on its own (section 4).

Two things to know:

- The stage targets must run one after another. Given together with
  `-j`, `_bootstrap-tools` removes the temporary tree that `_legacy`
  is working in, and the run fails with the misleading message
  "CPUTYPE global should be set with ?=" (`Makefile.inc1:621-625`,
  whose sub-make has lost its working directory).
- `make.py` sets `CC` from `--host-bindir` (default `/usr/bin`) and
  `--host-compiler-type` (default `cc`). On Fedora `cc` is GCC, so the
  host tools are built with GCC and only `XCC` (the FreeBSD target
  compiler) is clang. Both compilers work for the bootstrap stage.

## 2. How the support works

- **make.py** (`tools/build/make.py`) builds bmake 20251111 from
  `contrib/bmake` with its own `boot-strap` script into
  `<objdir>/bmake-install`, with the default system path
  `.../share/mk` and the machine fixed to amd64
  (`tools/build/make.py:88-155`, the machine at line 117 with a
  TODO). It checks the version and the configure arguments to decide
  whether to rebuild. Then it infers `CC`, `CXX`, `CPP`, `XCC`, `XCXX`,
  `XCPP`, `XLD`, unsets Fedora's bash function exports, and executes
  bmake on the top-level `Makefile`. On a host that is not FreeBSD it
  requires `TARGET` and `TARGET_ARCH`.
- **Makefile.inc1** sets `CROSSBUILD_HOST` (line 198) when
  `.MAKE.OS` is not FreeBSD. That forces `NO_ROOT` and `DB_FROM_SRC`
  (lines 208-213), a strict `PATH` limited to the temporary tree
  (line 660), and `BOOTSTRAP_ALL_TOOLS` (line 2554), so that tools
  the build needs are built from FreeBSD's sources and never taken
  from the host.
- **Stage 1.1, legacy** (`Makefile.inc1:2506-2523`) builds
  `tools/build`: the static library `libegacy.a` and a tree of
  headers in `<WORLDTMP>/legacy/usr/include`. It also links the host
  programs listed in `_host_tools_to_symlink`
  (`tools/build/Makefile:413-416`: basename, bzip2, chmod, chown, cmp,
  comm, cp, date, dd, dirname, echo, env, false, find, fmt, gzip, head,
  hostname, id, ln, ls, mkdir, mv, nice, patch, rm, sleep, stat, tee,
  time, touch, tr, true, uname, uniq, wc, which, xz and a few others)
  into `<WORLDTMP>/legacy/bin`, and on Linux and macOS links
  `/bin/bash` as `sh` there (lines 443-446). The build only passes
  options to these that all three systems accept.
- **Stage 1.2, bootstrap-tools** (`Makefile.inc1:2896-2965`) builds
  each tool in its own directory with `obj`, `all` and `install`,
  using the environment `BMAKEENV` and the arguments `BSARGS`
  (`Makefile.inc1:759-788`). The important parts are
  `MAKEFLAGS="-m tools/build/mk ..."`, `BOOTSTRAPPING=0`,
  `-DNO_SHARED`, `-DNO_PIC`, `MK_MAN=no`, `MK_TESTS=no`, and
  `INSTALL="sh tools/install.sh"`.
- **tools/build/mk** holds a `bsd.prog.mk` and a `bsd.lib.mk` that
  include FreeBSD's own `share/mk` files between
  `Makefile.boot.pre` and `Makefile.boot`. Because `-m tools/build/mk`
  comes first, a program's own `.include <bsd.prog.mk>` finds these
  wrappers. No program Makefile is changed. This is the mechanism
  mkfreebase can build on.
  - `Makefile.boot.pre` switches off what does not work off FreeBSD:
    `NO_SHARED=no` (link dynamically, since Linux distributions lack
    static libc and macOS cannot link statically), `MK_PIE=no`,
    `MK_DEBUG_FILES=no`.
  - `Makefile.boot` (103 lines) adds
    `-I<WORLDTMP>/legacy/usr/include`, then
    `tools/build/cross-build/include/linux` or `.../mac`, then
    `.../common`, and `-DHAVE_NBTOOL_CONFIG_H=1`, `-D_GNU_SOURCE=1` on
    Linux, `-D_DARWIN_C_SOURCE=1` on macOS. It links `-legacy`
    `-lresolv` and on Linux `-pthread` (and `-lfts` on musl). It sets
    `AR`, `RANLIB` and `NM` to the host's `/usr/bin` tools, and points
    `LIBMD`, `LIBNV`, `LIBSBUF`, `LIBZ` and others at static copies in
    the legacy tree. It stops the build with an error when a Makefile
    adds `${SRCTOP}/sys` or `${SRCTOP}/include` to `CFLAGS`
    (lines 84-98), because host programs must not see FreeBSD's
    kernel headers.
- **The compatibility headers** in `tools/build/cross-build/include`
  wrap the host's headers: `common` (27 files), `linux` (35) and
  `mac` (12). They use `#include_next` and add FreeBSD's
  declarations; some rename functions whose host version behaves
  differently (`getopt` to `__freebsd_getopt`, `dbopen` to
  `__freebsd_dbopen`).
- **A second mechanism** exists for the DIRDEPS (meta mode) build:
  with `MACHINE=host`, `share/mk/src.init.mk` and
  `share/mk/src.init.linux.mk` add the same headers and `LIBADD+=
  egacy`. It is not used by `buildworld` and was not tried.

## 3. What already builds on Linux and macOS

FreeBSD's CI (`.github/workflows/cross-bootstrap-tools.yml`) runs
`kernel-toolchain` and `buildkernel` on ubuntu-22.04, ubuntu-24.04 and
macos-latest, for amd64 and aarch64 targets. So everything below is
tested on both host systems by FreeBSD itself, but only in the form
the bootstrap needs.

On Linux, in the run of section 1, stage 1.2 built 56 programs from
FreeBSD's sources, among them awk, bintrans (uuencode, uudecode),
cap_mkdb, cat, cut, expr, file2c, gencat, grep (with egrep, fgrep,
zgrep and others), install (xinstall), join, jot, lex, m4, make
(bmake), mandoc, md5, mkfifo, mktemp, mtree, pwd_mkdb, realpath,
rmdir, sed, services_mkdb, sort, test, truncate, tsort, xargs, yacc,
zic, localedef and the build tools (config, crunchgen, rpcgen, dtc,
mkimg, makefs and others). They are ordinary dynamically linked
programs against glibc.

The list is the same on macOS by construction (`Makefile.inc1:2780-
2830`); the differences are in the headers and in `libegacy`
(`secure_getenv`, `mempcpy` added on macOS; `strmode`, `strlcpy`,
`fls*`, `fgetln`, `closefrom`, `getprogname` and `strtofflags` added
on Linux).

Some of these are not the full program. 18 program Makefiles test
`BOOTSTRAPPING` and build less when it is set (`bin/cat`,
`sbin/md5`, `usr.bin/grep`, `usr.bin/xinstall`, `usr.sbin/pwd_mkdb`
and others). The bootstrap `cat`, for one, is built with
`-DBOOTSTRAP_CAT` (`bin/cat/Makefile:9`) and accepts only `-l` and
`-u`.

## 4. Building one program outside buildworld

After stages 1.1 and 1.2 the legacy tree can be used to build any
program directory with its own, unchanged Makefile:

```
cd upstream/freebsd/bin/echo
env INSTALL="sh <src>/tools/install.sh" WORLDTMP=<WORLDTMP> \
    TOOLS_PREFIX=<WORLDTMP> \
    PATH=<WORLDTMP>/legacy/bin:/usr/bin:/bin \
    MAKEFLAGS="-m <src>/tools/build/mk -m <src>/share/mk" \
    <objdir>/bmake-install/bin/bmake MAKEOBJDIRPREFIX=<objdir2> \
    BOOTSTRAPPING=0 -DNO_CPU_CFLAGS -DNO_PIC -DNO_SHARED \
    MK_TESTS=no MK_MAN=no MK_WERROR=no MK_SSP=no MK_CTF=no \
    MK_AUTO_OBJ=yes all
```

`<WORLDTMP>` is `<objdir>/<src>/amd64.amd64/tmp`. `bin/echo` builds
this way with its own Makefile and runs. Installing works with
`DESTDIR` once the target directories exist:

- FreeBSD makes the directories from the mtree specifications
  (`etc/mtree/BSD.root.dist`, `BSD.usr.dist` and others) before it
  installs anything, so `install` into an empty `DESTDIR` fails with
  "No such file or directory".
- The bootstrap `INSTALL` is `tools/install.sh`, a shim that drops
  `-o`, `-g` and the METALOG options. FreeBSD's own install
  (`usr.bin/xinstall`, built in stage 1.2) has `-U` and `-M METALOG`
  for installs without root; the world stage uses it as
  `INSTALL="install -U"` (`Makefile.inc1:852-855`).

What this recipe does not give, and the build design (roadmap
step 6) has to decide:

- `BOOTSTRAPPING` must not be set for mkfreebase's programs, or the
  18 Makefiles above build reduced programs. Without it,
  `share/mk/src.libnames.mk` and the Makefiles take their FreeBSD
  paths (for example `LIBADD` with libcasper in `usr.bin/head`).
- The FreeBSD libraries that programs name in `LIBADD` (libutil,
  libxo, libcasper, libsbuf, libnv, libmd and others) must be built
  for the host first, from `lib/`, as the bootstrap does for libmd,
  libnv, libsbuf and libz.
- The guard against `${SRCTOP}/sys` in `CFLAGS` stops 27
  directories, none of them classed portable (they are kernel tools
  and ZFS). For installed programs the rule is right.

`scripts/survey-userland.sh` applies the recipe to every program
directory; the results are in `notes/userland-15.2.tsv` and are
summarised in `notes/userland.md`.

## 5. What the compatibility code covers and lacks

Covers (for the bootstrap tools; `tools/build/Makefile:60-290`):

- functions: `getopt` and `getopt_long` (FreeBSD's), FreeBSD's Berkeley
  DB, `getcap`, `err` and `warn` variants, `stringlist`, `setmode`,
  `strtonum`, `mergesort`, `heapsort`, `reallocf`, `rpmatch`,
  `strmode`, `strlcpy`/`strlcat` (when glibc lacks them), `fls*`,
  `fgetln`, `fgetwln`, `closefrom`, `getprogname`, `strtofflags`,
  `arc4random` (FreeBSD's ChaCha20), `expand_number`, `fparseln`,
  `secure_getenv` and `mempcpy` (macOS), `pwcache`, `vis`/`unvis`,
  `reallocarray`, `utimensat`/`futimens`, `explicit_bzero` and
  `fspacectl` when the host lacks them;
- stubs: Capsicum and libcasper (`capsicum_stubs.c`,
  `capsicum_helpers.h`, `libcasper.h`, the `cap_fileargs` and
  `cap_net` headers), a fake `sysctl` for `tzsetup`;
- headers: `sys/queue.h`, `sys/tree.h`, `sys/sbuf.h`, `nv.h`,
  `bitstring.h`, `stdckdint.h`, the ELF headers and others copied
  into the legacy tree, and the wrappers in `cross-build/include`.

The choice of what to add is made by `grep -c` on the host's header
files under `/usr/include` or the macOS SDK, plus fixed lists per
system. It tests text, not what the compiler sees, and for a cross
build it looks at the build host's headers, not the target's.

Lacks, from the survey of the programs classed portable (79
failures, `notes/userland.md`):

- signals and constants: `SIGINFO` (6 programs: chmod, chown, cp, rm,
  sleep, time), `SIZE_T_MAX`, `D_MD_ORDER` (4), `ARG_MAX`,
  `INFTIM`, `SIG2STR_MAX`, `REG_NOSPEC`, `O_EXLOCK`, `VDSUSP`,
  `TIOCGETA`, `SPECNAMELEN`, `CLOCK_REALTIME_FAST`, `CTL_KERN`;
- structure members: `struct dirent` `d_namlen` (3), `struct stat`
  `st_birthtim` (ls), `struct sockaddr_un` `sun_len` (tee),
  `struct passwd` `pw_change`;
- functions: `nextwctype` (tr), `fgetwln`, `iconvctl`,
  `crypt_set_format`, `chflags`, `sys_errlist`;
- headers and libraries: libxo (df, du, wc), kqueue `sys/event.h`
  (tail, pwait), libedit `histedit.h` (3), `timeconv.h` (who, last),
  `login_cap.h` (env and others), libsbuf, libnv, libcasper and
  `cap_fileargs` as libraries (head), `uuid.h`, `sys/procctl.h`
  (timeout), `sys/cpuset.h` (nproc), `sys/acl.h` (mv), `fetch.h`,
  `lzma.h` and others.

Behaviour at run time is a separate question from building. One case
found: `jot 3` prints `%.0-1f` three times on glibc. `getformat()`
runs while `prec` is still -1 (`usr.bin/jot/jot.c:193-196`) and
builds the format `%.-1f`, which the C standard leaves undefined;
FreeBSD's libc ignores the negative precision and glibc prints the
conversion as text. This is a bug in FreeBSD's source that FreeBSD's
libc hides. Under the owner's rule (behave as FreeBSD does,
2026-12-19) it is fixed so that `jot` behaves as on FreeBSD: in the
compatibility library if that can be done cleanly, otherwise with a
small, recorded patch. A report to FreeBSD waits for the owner.

## 6. Conclusions for the build design

- FreeBSD's `tools/build/mk` wrapper around its own `share/mk`, put
  first with `-m`, is the existing, upstream-maintained way to build
  unchanged program Makefiles for Linux and macOS. mkfreebase can use
  the same mechanism with its own wrapper directory, without
  changing FreeBSD's files and without wrapper Makefiles per program.
- `libegacy` and the cross-build headers are the right starting point
  for the compatibility library, but they were written for build
  tools: they need FreeBSD's libraries (libutil, libxo, libcasper and
  the rest) built for the host, the missing items above, and a test
  of the run-time behaviour of what they replace.
- `make.py` is a convenience for FreeBSD's own `buildworld`; its
  bmake bootstrap is worth reusing (with the machine set per host),
  the rest is not needed.
