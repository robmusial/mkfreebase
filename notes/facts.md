# Facts

Facts the project's decisions (`notes/decisions.md`) rest on, each
with a note of how and when it was checked. A statement under "From
memory; check before relying on it" at the end has not been
verified: before relying on one, read the source and move it to a
confirmed section or correct it.

## Confirmed from the FreeBSD 15.2.0 sources (2026-12-19)

Checked against `upstream/freebsd` at tag `release/15.2.0`.

### Layout and licenses

- Program directories: 42 in `bin/`, 85 in `sbin/`, 273 in
  `usr.bin/` and 229 in `usr.sbin/`, each count including one
  `tests` directory. The Makefile of every program is there, also
  when its sources are in `contrib/` (`usr.bin/gh-bc` builds
  `contrib/bc`).
- Most program Makefiles name their libraries with `LIBADD`
  (308 Makefiles) and not `LDADD` (9).
- `gnu/` holds only Makefiles for `dialog` and `libdialog`
  (`MK_DIALOG`, default `no`) and GNU `diff3` (`MK_GNU_DIFF`, default
  `yes`), whose sources are in `contrib/dialog` and `contrib/diff`.
  `usr.bin/Makefile` builds FreeBSD's own `usr.bin/diff3` only when
  `MK_GNU_DIFF` is `no`. `usr.bin/diff` is always FreeBSD's own.
- `cddl/` holds the CDDL code: zfs, zpool, dtrace, the CTF tools and
  others (`MK_CDDL` and `MK_ZFS` default `yes`).
- `contrib/` directories whose top-level license file contains GPL
  text: `dialog`, `diff`, `pam-krb5` and `xz`. For the last two the
  GPL covers only part of the code or is one of two offered licenses;
  roadmap step 4 checks them file by file.
- No file in `bin/`, `sbin/`, `usr.bin/` or `usr.sbin/` has a GPL or
  CDDL SPDX tag. The tags there: BSD-2-Clause on 1283 files,
  BSD-3-Clause on 723, BSD-4-Clause on 126, and a few others (ISC,
  Beerware, Apache-2.0 WITH LLVM-exception, Caldera-no-preamble).
  Most of the BSD-4-Clause files are in system programs (makefs,
  the yp and rpc daemons, lpr, ifconfig and others); among the
  general tools they are in indent, pr, diff, uname and asa.
- `usr.bin/diff/diffreg.c` is tagged BSD-4-Clause and
  `usr.bin/diff3/diff3.c` is tagged
  `Caldera-no-preamble AND BSD-3-Clause`; both carry the Caldera
  license with its advertising clause. `usr.bin/diff` also links
  FreeBSD's internal `lib/libdiff` (from `contrib/libdiff`, ISC).
- Imports that provide standard commands, with their licenses: awk is
  `contrib/one-true-awk` (Lucent license); bc is Gavin D. Howard's in
  `contrib/bc` (BSD 2-clause); less is `contrib/less` (the two-clause
  "Less License"); mandoc is `contrib/mandoc`; libxo is
  `contrib/libxo` (Juniper Networks, BSD 2-clause, with its own
  `configure.ac`).
- The toolchain is `contrib/llvm-project` (clang, lld, lldb).
  `MK_LLVM_BINUTILS` defaults to `yes`, so `ar`, `nm`, `objcopy`,
  `size`, `strings` and the others are LLVM's; elftoolchain
  (`contrib/elftoolchain`) provides them otherwise.
- Other large imports: libarchive (`contrib/libarchive`, 3.8.11;
  bsdtar and bsdcpio), OpenSSH (`crypto/openssh`).
- Style documents: `share/man/man9/style.9` and
  `share/man/man5/style.Makefile.5`. The copyright header in
  `style.9` puts the copyright lines before the
  `SPDX-License-Identifier` line.

### Dependence on FreeBSD-only libraries

- Among the program Makefiles in `bin/`, `sbin/`, `usr.bin/` and
  `usr.sbin/`, 120 use libutil, 24 libxo, 21 libcasper, 18 libjail,
  18 libsbuf and 17 libkvm. The sources of 68 program directories
  call Capsicum functions.
- In the coreutils-like programs: `df`, `du` and `wc` link libxo;
  `head`, `tail`, `wc` and `md5` link libcasper and
  `libcap_fileargs`; `dd`, `df`, `du`, `env`, `head`, `ls`, `split`,
  `tail` and `truncate` link libutil; `sort`, `xinstall` and `md5`
  link libmd. `cat`, `chmod`, `cp`, `ln`, `mkdir`, `mv`, `rm`,
  `echo`, `cut`, `tr`, `uniq` and others name no library in their
  Makefile. That does not mean they use no FreeBSD-only interface:
  `bin/cat/cat.c` uses Capsicum and libcasper types and functions
  (`fileargs_t`, `cap_channel_t`). For such code `libegacy` has
  `capsicum_stubs.c`.

### Building on other hosts

- `tools/build/make.py` "makes it easier to build on non-FreeBSD
  systems by bootstrapping bmake and inferring required compiler
  variables" (its header). It builds bmake from `contrib/bmake`
  (version 20251111) and then runs FreeBSD's normal build targets.
  Options: `--host-bindir`, `--host-compiler-type`, `--cross-bindir`,
  `--cross-compiler-type`, `--cross-toolchain`,
  `--bootstrap-toolchain`, `--clean`, `--debug`. Its purpose is to
  build FreeBSD (`buildworld`, `buildkernel`) on a Linux or macOS
  host with a cross compiler, not to build programs that run on that
  host for their own sake.
- `Makefile.inc1` sets `CROSSBUILD_HOST` to the host's system name
  when the host is not FreeBSD. The stages `legacy` and
  `bootstrap-tools` then build the tools the build itself needs, to
  run on the host.
- `tools/build/Makefile` builds the compatibility library `libegacy`.
  On a host that is not FreeBSD it adds, among others, `getopt.c`,
  `getopt_long.c`, `getcap.c`, `err.c`, `stringlist.c`, `setmode.c`,
  `strtonum.c`, `merge.c`, `heapsort.c`, `reallocf.c`, `rpmatch.c`,
  `strmode.c`, `strlcpy.c`, `strlcat.c`, `fgetln_fallback.c`,
  `closefrom.c`, `progname.c`, `strtofflags.c`, `arc4random.c`,
  `expand_number.c`, `fparseln.c`, `fake_sysctl.c` and
  `capsicum_stubs.c`.
- `tools/build/cross-build/include` has compatibility headers in
  three sets: `common` (27 files), `linux` (35) and `mac` (12).
- Tools FreeBSD builds from its own sources on such a host include
  cat, m4, lex, yacc, mtree, makefs, mkimg, crunchgen, crunchide,
  zic, strfile, vtfontcvt, kldxref, etdump, kbdcontrol and
  gensnmptree. For basename, chmod, cp, ln, ls, mkdir, mv, rm, sh
  and others it links to the host's own programs
  (`_host_tools_to_symlink`). So only a small part of the userland
  is known to build on Linux and macOS today.
- FreeBSD tests this in CI: the workflow
  `.github/workflows/cross-bootstrap-tools.yml` runs on ubuntu-22.04,
  ubuntu-24.04 and macos-latest.
- `share/mk` has, besides `bsd.prog.mk`, `bsd.lib.mk` and
  `bsd.own.mk`, the files that tie a build to the source tree
  (`src.sys.mk`, `src.opts.mk`, `src.libnames.mk`, `src.init.mk`).
  A reduced set for bootstrapping is in `tools/build/mk`
  (`bsd.prog.mk`, `bsd.lib.mk`, `Makefile.boot`).

### Installing

- Each program directory gets its install directory from the
  `Makefile.inc` above it: `BINDIR?= /bin` in `bin/`, `/sbin` in
  `sbin/`, `/usr/bin` in `usr.bin/` and `/usr/sbin` in `usr.sbin/`.
- `share/mk/bsd.own.mk` sets the others, all with `?=`:
  `LIBDIR_BASE` (`/usr/lib`), `LIBEXECDIR` (`/usr/libexec`),
  `SHAREDIR` (`/usr/share`), `MANDIR` (`${SHAREDIR}/man/man`),
  `CONFDIR` (`/etc`), and the owners `BINOWN` (`root`) and `BINGRP`
  (`wheel`).
- `bsd.prog.mk` installs a program to
  `${DESTDIR}${BINDIR}/${PROGNAME}`.
- The option `INSTALL_AS_USER` (`WITH_INSTALL_AS_USER`) makes "install
  targets succeed for non-root users by installing files with owner
  and group attributes set to that of the user running the make
  command"; `DESTDIR` must then point to a directory the user can
  write to. `NO_ROOT` is a second mechanism, which records ownership
  in a metalog.
- Man pages are compressed with `COMPRESS_CMD` (`gzip -cn`, extension
  `.gz`) unless `MK_MANCOMPRESS` is `no`.
- On Fedora 44 the host's `man` (man-db 2.13.1 with groff-base
  1.23.0) formats FreeBSD's mdoc pages, also when they are compressed
  with gzip and found through `MANPATH` in a `usr/share/man/man1`
  directory. Checked with `bin/cat/cat.1` on 2026-12-19.
- Places where `share/mk` reads optional files of the builder:
  `sys.mk` includes `local.sys.env.mk` and `local.sys.mk` if they
  exist, and `bsd.init.mk` includes `local.init.mk`. FreeBSD's tree
  has files of those names for its own build.
- `bin/mv/mv.c` runs `_PATH_CP` and `_PATH_RM`;
  `usr.bin/xinstall/xinstall.c` and `usr.bin/who/who.c` also use
  fixed paths.

### Tests

- Tests sit next to the sources, in a `tests` directory of the
  program: 143 of the 625 program directories have one. Among the
  coreutils-like programs, cat, chmod, cp, date, dd, echo, ln, ls,
  mkdir, mv, pwd, rm, rmdir, sleep, test, expr, basename, cut,
  dirname, du, env, head, join, printf, seq, sort, split, stat, tail,
  tee, touch, tr, uniq, wc, xinstall, mktemp, yes, truncate, fold,
  comm, csplit, tsort, pr, hexdump and chown have tests; df, stty,
  sync, id, nl, paste, who, true, false, uname, tty, nohup, nice,
  mkfifo, fmt, expand, cksum, logname, pathchk and users have none.
- Kinds of test programs in those directories, by Makefile variable:
  `ATF_TESTS_SH` 122, `TAP_TESTS_SH` 47, `NETBSD_ATF_TESTS_SH` 18
  (tests taken from `contrib/netbsd-tests`), `ATF_TESTS_C` 8,
  `PLAIN_TESTS_SH` 4.
- ATF and Kyua are imports: `contrib/atf` and `contrib/kyua` (Kyua
  0.14).

### Releases

From `https://www.freebsd.org/releases/` (2026-12-19): 15.2 was
released on December 15, 2026 and is supported until September 30,
2027; 15.1 on June 16, 2026 (until March 31, 2027); 14.5 on September
8, 2026; 14.4 on March 10, 2026. Each stable branch gets a release
about every six months, and a release is supported for about nine
months. Release tags in git have the form `release/15.2.0`, and
patch levels have tags of their own (`release/15.0.0-p1`). On
2026-12-19 the `releng/15.2` branch was still at the release commit,
so 15.2 had no patch level yet; `releng/15.1` was at
`15.1-RELEASE-p8` (`BRANCH` in `sys/conf/newvers.sh`).

## Results of roadmap steps 2 to 4 (2026-12-19)

Run on Fedora (x86_64); details in the other notes.

- **FreeBSD's bootstrap stages run on Fedora.** `tools/build/make.py`
  with the targets `_worldtmp`, `_legacy` and `_bootstrap-tools`, one
  after another, succeeds in about half a minute with 32 jobs and
  builds 56 programs from FreeBSD's sources (awk, sed, grep, sort,
  cut, xargs, install, m4, lex, yacc, mtree, bmake and others). The
  targets must not be given together with `-j`.
- **One program builds outside `buildworld`** with its own unchanged
  Makefile when bmake is run with `-m tools/build/mk -m share/mk` and
  the bootstrap environment (`notes/freebsd-cross-build.md`,
  section 4). `tools/build/mk/bsd.prog.mk` wraps FreeBSD's own
  `share/mk/bsd.prog.mk` and adds libegacy and the cross-build
  headers. This answers the question of how FreeBSD's `share/mk`
  builds for a host that is not FreeBSD: through that wrapper
  directory, without wrapper Makefiles.
- **`BOOTSTRAPPING` changes programs.** 18 program Makefiles build a
  reduced program when it is set (the bootstrap `cat` accepts only
  `-l` and `-u`). mkfreebase must build without it, and so must build
  FreeBSD's libraries (libutil, libxo, libcasper and others) for the
  host.
- **Of the 642 program directories**, 212 are classed portable, 40
  imports, 371 kernel and 19 toolchain (after the reclassification
  of 2026-12-19). Of the 205 portable ones in
  FreeBSD's default build, 115 build alone on Linux today with no
  change. The failures come from a short list of missing items:
  `SIGINFO`, `st_birthtim`, `d_namlen`, `sun_len`, `D_MD_ORDER`,
  `SIZE_T_MAX`, kqueue, libxo, libedit, libcasper as a library and
  others (`notes/freebsd-cross-build.md`, section 5).
- **A portability bug in FreeBSD's sources:** `jot` builds the format
  `%.-1f` before it sets the default precision
  (`usr.bin/jot/jot.c:193-196`); glibc prints it as text.
- **NetBSD's model:** take the single POSIX sh entry point, its shell
  check, the clean environment, the bmake bootstrap from source, the
  `bmake-<target>` wrapper script, `MAKEOBJDIRPREFIX` and the read-back
  of final paths; adapt target names, compiler selection, `-U`; leave
  the toolchain build, `tools/Makefile.host` and the `nb` prefix
  (`notes/netbsd-build-sh.md`, section 2). For the compatibility
  library, FreeBSD's approach (shadow headers with `#include_next`,
  no change to the programs) fits the project's rules better than
  libnbcompat's (`#include "nbtool_config.h"` in every program), but
  its `grep` of the host's headers should become real compile tests.

## Confirmed by the build and the tests (Phases 3 to 5, 2026-12-19)

These were listed under "From memory" before; the coreutils group
settled them on both hosts. The details are in
`notes/build-design.md` and `notes/coreutils-review.md`.

- **`libegacy` and the cross-build headers do not give the full
  programs FreeBSD's behaviour at run time.** They are written for
  the bootstrap tools. What the tests showed is covered by libmkfb:
  the stub of `check_utility_compat()` that returns 1 (expr), an
  unsigned `OFF_MAX` (dd), glibc's unsigned `wint_t` (regular
  expressions), wide-character stdio on byte streams, `dirname`,
  `mkstemp`, the host's error messages and others.
- **What holds for building on Linux holds on macOS,** with macOS's
  own list of missing interfaces (`pipe2`, `ppoll`,
  `copy_file_range`, `strverscmp`, `getpwent_r` and others). The
  whole group builds there, also with a plain `PATH`.
- **FreeBSD's test scripts find the program under test through
  `PATH`,** so they run against an install root. The few that name
  a path do not (echo's `append_c_output` runs `/bin/echo`). The
  tests run under FreeBSD's ATF built on the host, with the
  project's runner in place of Kyua, and they need FreeBSD's own sh
  and tools around them (`groups/testtools`).
- **macOS's `man` is mandoc** and formats FreeBSD's mdoc pages
  through `MANPATH`, as Fedora's man-db with groff does.

## Confirmed on 2026-12-20

These were listed under "From memory" before.

- **The University of California withdrew the advertising clause**
  of its 4-clause license on 1999-07-22: FreeBSD's `COPYRIGHT` file
  carries the letter of its Office of Technology Licensing, which
  deletes the clause from "those BSD Unix files containing it". It
  speaks for the Regents only; a file with another copyright holder
  and the clause keeps it for that holder. `NOTICES` reproduces
  every notice as the file has it, so nothing depends on the
  reading.
- **Kyua and ATF are repositories of FreeBSD's GitHub
  organisation** (`https://github.com/freebsd/kyua`,
  `https://github.com/freebsd/atf`; both answer). The project builds
  the ATF in FreeBSD's tree (`contrib/atf`) and does not build Kyua.
- **`pkg` orders the version forms as upgrades need**
  (`notes/decisions.md`, "Install layout and versioning", point 7).
- **The FreeBSD virtual machine runs 15.2-RELEASE** and records the
  expected results of the project's test cases
  (`notes/build-design.md`, "Test hosts").

## Confirmed on 2026-12-21

From the builds on the Phase 9 hosts:

- **The GNU C library 2.43 of Ubuntu 26.04** names a member of
  `<bits/struct_mutex.h>` `__unused`, the name of a macro of
  FreeBSD's `<sys/cdefs.h>`; C++ rejects the result. Its
  `<sys/mount.h>` includes `<fcntl.h>`, which Fedora's does not.
- **The libzstd of Debian 13, Ubuntu 26.04 and AlmaLinux 10 does not
  export its thread pool** (`POOL_create` and the other `POOL_`
  functions), which FreeBSD's zstd(1) calls; Fedora's does. The
  feature test now calls the function, so that those hosts build
  FreeBSD's libzstd.
- **On aarch64, the GNU C library's `<signal.h>` reaches
  `<sys/user.h>`** through `<sys/ucontext.h>` and `<sys/procfs.h>`;
  FreeBSD's `<sys/user.h>` must not stand in for it there.
- **musl 1.2.6 (Alpine 3.25) lacks**, of what the groups use:
  sigblock(), sigsetmask() and sigmask(), rpmatch(), strptime_l(),
  fgetwln(), innetgr(), getrpcbyname(), rresvport_af(), rcmd(), the
  RFC 3542 routing header functions, `<fstab.h>`, `<ttyent.h>`,
  daddr_t, `MAXNAMLEN`, `_PATH_CSHELL`, `_PATH_SERVICES`,
  `__va_copy`, `GLOB_BRACE` and `GLOB_ALTDIRFUNC`; its `wint_t` is
  unsigned, and its BUFSIZ is 1024 with a PATH_MAX of 4096. It also
  differs where it has the function: printf(3) ignores the length
  modifier q; strftime(3) lacks %k and %l; strptime(3) accepts %s
  without setting the time; setlocale(3) with an empty name and no
  locale variables gives C.UTF-8; its C locale reads the bytes 0x80
  to 0xff as 0xdf80 to 0xdfff; vswprintf(3) fails on the wide
  characters 0x80 to 0xff in the C locale; catgets(3) crashes on the
  (nl_catd)-1 of a failed catopen(3).
- **The minimal container images of Debian, Ubuntu and AlmaLinux
  have only the `C.UTF-8` locale**; Alpine has no locale list and no
  locale(1), so man(1) warns that it cannot run it. Debian's and
  Ubuntu's have no `/etc/protocols` or `/etc/services` without the
  netbase package.

## Confirmed on 2026-12-22

From the builds on the BSD hosts (roadmap step 29):

- **Virtual machines on Fedora Asahi Remix** (Apple M1, 16 KB
  pages, QEMU with KVM): FreeBSD 15.2 and the OpenBSD 8.0 installer
  boot for arm64 with Fedora's edk2 firmware. NetBSD 11.1's arm64
  kernel panics in `arm_efirt_init` with that firmware, and boots
  with QEMU's direct kernel boot (`-kernel netbsd-GENERIC64.img
  -append root=dk1`).
- **QEMU's user network gives a guest an IPv6 address** (`fec0::`)
  with no route out; NetBSD's pkg_add(1) and ftp(1) try the IPv6
  address of a host name first and wait without end. IPv4 works.
- **OpenBSD 8.0's vio(4) on arm64 under KVM stops during a large
  transfer** ("vio0: device needs reset", and the network is gone
  until a reboot); the emulated Intel 82540EM (em(4), QEMU's
  `e1000`) does not.
- **FreeBSD's enigma(1) is not the same on amd64 and arm64:** its
  key schedule relies on signed integer overflow, which clang at
  `-O2` compiles differently for arm64. FreeBSD 15.2's own
  `/usr/bin/enigma` on arm64 gives other ciphertext than on amd64
  for the same key (with `-O1` or `-fwrapv` it gives amd64's). The
  project's case is recorded on amd64, so it fails on arm64 for
  FreeBSD itself; mkfreebase's build gives FreeBSD's arm64 result.
- **sh's trap and wait tests need the signals not ignored on entry:**
  a non-interactive shell cannot trap a signal that was ignored when
  it started (POSIX), so tests run under nohup(1) or as an `&` job of
  a non-interactive shell fail 8 of FreeBSD's sh cases (trap1,
  trap13, trap14, wait4, wait5, locale2, bg12, redirection_error8).
- **NetBSD 11.1:** the ctype(3) functions fault on a negative argument
  other than EOF (FreeBSD's return 0); iconv_open(3) fails with
  EINVAL for the empty name that FreeBSD's takes as the locale's
  codeset; open(2) with `O_NOFOLLOW` fails on a symbolic link with
  EFTYPE (FreeBSD: EMLINK; OpenBSD: ELOOP); its UTF-8 locales put
  `\f` and `\v` in the blank class; its arm64 image mounts the root
  with `noatime`, under which even an explicit access time is not
  stored. `read(2)` of a directory returns its raw entries;
  the base system has ftpd; there is no setresuid(2) or
  setresgid(2); `<unistd.h>` declares vfork(2) with `__RENAME` to
  `__vfork14`, so a program's `#define vfork fork` renames fork in
  that declaration; its sh splits the value of `local a=$x` on
  white space; its C library exports malloc_usable_size(3) only as
  `__je_malloc_usable_size`.
- **OpenBSD 8.0:** no utmpx (utmp, wtmp and lastlog only), no
  iconv(3) in the base system (the libiconv package has it), no PAM
  (BSD Authentication); crypt(3) has bcrypt only; the mkstemp(3)
  family fails with EINVAL unless the template ends in six X's;
  printf(3) aborts the program on `%n` and has no `%C`; localtime(3)
  ignores a `TZ` file outside `/usr/share/zoneinfo`; realpath(3)
  leaves the buffer unset when it fails; pledge(2) no
  longer has the promise `tmppath`; `<arpa/nameser.h>` is BIND 4's;
  malloc(3) cannot report the size of a block. Its grep has no `\|`
  in basic expressions; its sh (ksh) rejects an unescaped `(` inside
  `${...}`; its clang rejects the `#include_next(<...>)` form.
  LibreSSL lacks DANE, Ed448 and `EVP_CIPHER_CTX_get_updated_iv()`.

From the audit of the BSD host port (same day), each seen on the
host or read in its sources:

- **NetBSD's setreuid(2) sets the saved user ID only when the real
  one changes** (`sys/kern/kern_prot.c`, `sys_setreuid`): with real
  ID 1000 and effective and saved ID 0, `setreuid(1000, 1000)`
  leaves the saved ID 0, and `seteuid(0)` then succeeds. setuid(2)
  sets all three, for the superuser and for a process whose real ID
  is the one asked for. setregid(2) and setgid(2) do the same.
- **OpenBSD's `sigset_t` is one 32-bit word;** NetBSD's and
  FreeBSD's are four. A structure of FreeBSD's that is compiled on
  the host has the host's type in it (`struct kinfo_proc`'s signal
  sets, in `<sys/user.h>`).
- **`NZERO` is 20 on NetBSD (`<sys/syslimits.h>`) and OpenBSD
  (`<sys/param.h>`),** and both kernels report a process's nice
  value above it. The programs here see FreeBSD's `NZERO`, 0.
- **OpenBSD's `KERN_PROC_ALL` leaves out the kernel's threads;**
  `KERN_PROC_KTHREAD` has them too. Its kernel does not maintain
  `p_swtime` (always 0).
- **NetBSD's and OpenBSD's FFS store any file flag** inside the
  settable masks, with or without a meaning: `chflags(2)` with
  FreeBSD's `UF_NOUNLINK` succeeds, and the file can still be
  removed.
- **NetBSD's `vfs.generic.fstypes` has no fixed number** (it is
  created when the kernel starts); number 3 below `vfs.generic` is
  `usermount`. NetBSD's `DIOCMWEDGES` is `_IOR('d', 131, int)`,
  FreeBSD's `DIOCGFWHEADS` with another type of the same size.
- **NetBSD names a process after the file a symbolic link leads
  to** (`sleep` for a link named `sleep.txt`), where FreeBSD and
  OpenBSD keep the link's name; pgrep's and pkill's `-x` cases start
  such a link. NetBSD has no `/var/empty`, which xargs's
  `parallel1` case tests for. Its dynamic linker cannot map its
  memory under the 32 MB address space limit of tail's
  `longfile_r_enomem` case.
- **fstat(1) on NetBSD and OpenBSD,** given directories, lists the
  processes that have one open or as their working directory, with
  the process ID in the third column.
- **`CFLAGS:= ... ${CFLAGS}` in a make file read after `bsd.prog.mk`
  loses `-MD`:** share/mk adds the dependency flags to `CFLAGS` under
  a condition on `.TARGET`, which is empty when the assignment
  expands it. The directory is then compiled without `.depend.*`
  files, and the notices and the release manifest, which are made
  from them, miss its sources.
- **glibc's strtol(3) stores no end pointer for a base that is not
  valid;** NetBSD's stores the start of the string.
- **OpenBSD's file times move with the clock tick** (10 ms at 100
  Hz): two files made one after the other often have the same
  modification time, in 8 of 20 runs of ls's `t_flag` case, which
  expects the second to be newer. NetBSD's and FreeBSD's are finer.

## Confirmed from the NetBSD 11.1 sources (2026-12-19)

Checked against `reference/netbsd/11.1/src`. Only what bears on the
build infrastructure is kept here.

- **`build.sh` host tools:** `build.sh` first builds nbmake with
  `tools/make/configure`. Then `tools/Makefile` builds, among others,
  `host-mkdep`, `compat` (libnbcompat), `binstall` (installed as
  `${MACHINE_GNU_PLATFORM}-install`), `date`, `mktemp`, `sed`, `cat`,
  `gzip`, `join`, `m4`, `tsort`, `what`, `yacc`, `awk`, `lex`,
  `grep`, `pax`, `cksum`, `mtree`, `hexdump`, `stat`, `mknod`,
  `pwd_mkdb`, `zic` and the toolchain. Tool names take the prefix
  `_TOOL_PREFIX` (`nb`): `nbsed`, `nbmtree`, `nbcat`.
- **How `tools/` builds an unchanged NetBSD program:** each
  `tools/<name>/Makefile` sets `HOSTPROGNAME` and `HOST_SRCDIR` (for
  example `bin/cat`) and includes `tools/Makefile.host`. That file
  sets `.CURDIR` to the program's directory, includes the program's
  own Makefile, switches `.CURDIR` back and builds with
  `bsd.hostprog.mk`. `bsd.prog.mk` is wrapped in `.ifndef HOSTPROG`,
  so the program's `.include <bsd.prog.mk>` adds nothing. The host
  compiler and tools come from `share/mk/bsd.host.mk` (`HOST_CC`,
  `HOST_CFLAGS`, `HOST_CPPFLAGS`, `HOST_LDFLAGS`, `HOST_AR`,
  `HOST_SH` and others).
- **libnbcompat in `tools/compat`** is an autoconf project
  (`configure.ac`) that generates `nbtool_config.h` and `defs.mk`.
  `defs.mk` adds `-DHAVE_NBTOOL_CONFIG_H=1 -D_FILE_OFFSET_BITS=64` and
  the compat include directories to `HOST_CPPFLAGS`, and
  `-lnbcompat` to `LDADD`. NetBSD's sources test
  `HAVE_NBTOOL_CONFIG_H` to include it (`bin/cat/cat.c`,
  `usr.bin/stat/stat.c`). The library is mostly NetBSD's own
  `lib/libc` sources (fts, glob, regex, vis, md5, sha2, getopt_long,
  strlcpy, strtonum, reallocarray, err and warn, and others).
- **The release source sets** are at
  `https://cdn.netbsd.org/pub/NetBSD/NetBSD-<release>/source/sets/`
  (`src`, `gnusrc`, `sharesrc`, `syssrc`, `xsrc`), each a `.tgz`
  with `MD5` and `SHA512` files. The git mirror
  `https://github.com/NetBSD/src` has release branches and no tags,
  so an exact release comes from the sets (or from CVS, tag
  `netbsd-11-1-RELEASE`).

## From memory; check before relying on it

- That the ports framework assumes FreeBSD (`OPSYS` and `OSVERSION`
  checks, base libraries, FreeBSD tool behaviour), has no bootstrap
  for other systems, and that DragonFly BSD needs a translation layer
  for it (DeltaPorts). Roadmap step 23.
- That macOS's userland is derived from FreeBSD's, so that FreeBSD's
  programs behave much like the ones macOS users know.
- The descriptions of chimerautils and lobase under "Prior art to
  study" in `notes/decisions.md`.
