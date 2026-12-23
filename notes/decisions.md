# Decisions

The project's goals, its decisions with the reasons for them, the
options that were turned down and the open questions. Update this
file when a decision is made or changes. The facts the decisions
rest on, with a note of how each was checked, are in
`notes/facts.md`. Longer study notes and data:

- `notes/freebsd-cross-build.md`: FreeBSD's support for building on
  other hosts (roadmap step 2);
- `notes/netbsd-build-sh.md`: NetBSD's `build.sh` as the model
  (step 3);
- `notes/userland.md`, `notes/userland-classes.tsv` and
  `notes/userland-15.2.tsv`: the classification of the userland
  (step 4), made with `scripts/survey-userland.sh`;
- `notes/build-design.md`: the build as built;
- `notes/platforms.md`: the systems and CPU architectures.

## Goals

Set on 2026-12-19:

- The FreeBSD userland, on multiple operating systems, on multiple
  CPU architectures, packaged like the GNU tools.
- A cross-build and portability infrastructure like the one NetBSD
  has (`build.sh`), made for FreeBSD's sources.
- As little as possible is modified.
- The toolchain (LLVM, clang, binutils) is not touched: it is tied to
  the system, while the project is aimed first at installs without
  root, and its upstreams already provide packages.
- Later, as a nice-to-have: extend FreeBSD's ports to be more like
  pkgsrc, that is, usable on other systems.
- The work stays in a state that FreeBSD's developers could use and
  contribute to.

## Decisions (2026-12-19)

- **Upstream is FreeBSD, and only FreeBSD.** One upstream covers the
  whole userland, including the tools NetBSD has only as GPL code
  (diff, diff3). FreeBSD is working on a policy for LLM-assisted
  contributions, while NetBSD's rules exclude them (see "FreeBSD and
  LLM-assisted work"). FreeBSD's userland also has the most features
  of the BSDs. The costs: its tools depend on more FreeBSD-only
  interfaces (libxo, Capsicum and libcasper, libutil; counted in
  `notes/facts.md`), and its support for
  building on other hosts covers only the bootstrap tools of a
  FreeBSD build, so the infrastructure for building the userland
  *for* other systems has to be made.
- **Goal: the same behaviour everywhere.** Every command takes the
  same options and behaves the same on every system. The standard is
  FreeBSD's program; its options are whatever that program has.
  Being like GNU, or unlike it, is not a goal either way.
- **Not a replacement for FreeBSD.** The project makes FreeBSD's
  userland available elsewhere. It should stay in a state FreeBSD's
  developers could work with: FreeBSD's style, clear provenance of
  every import, and LLM assistance disclosed.
- **Follow FreeBSD's releases only.** The project starts on the
  newest release, 15.2-RELEASE (tag `release/15.2.0`), and moves to
  the next one when it is out, in 2027. FreeBSD makes a release on
  each stable branch about every six months (`notes/facts.md`,
  "Releases"). The release's patch levels are followed as well
  (`15.2-RELEASE-p1` and later, the security and errata fixes on the
  `releng/15.2` branch), since they are fixes to the same release.
  The sources are used unmodified; the project's own patch set stays
  as small as possible, and its size is the measure of each move to
  a new release.
- **Change as little as possible: the build uses FreeBSD's own
  `share/mk`.** FreeBSD's per-program Makefiles (`PROG=`, `SRCS=`,
  `LIBADD=`) build unchanged under bmake, with FreeBSD's `share/mk`
  as it is: it is the cleaner base, and as little as possible is
  modified. What the project adds goes in files of its own; how they
  hook into `share/mk` is part of roadmap step 6.
- **The build infrastructure is modelled on NetBSD's `build.sh`:**
  one entry point that bootstraps bmake, builds the compatibility
  library, and builds the programs for the host or for another
  system or CPU. The starting material is FreeBSD's own support for
  building on Linux and macOS (`tools/build/make.py`,
  `tools/build/`, `tools/build/cross-build/`). The design is roadmap
  step 6.
- **No compiler is built or shipped.** Native builds use the host's C
  compiler. Cross builds use a cross compiler that is already
  installed, for example `clang --target=...`. NetBSD's `build.sh`
  builds its own cross compiler; mkfreebase does not copy that part.
- **The compatibility library is the counterpart of gnulib.** It
  starts from what FreeBSD's cross-build support already has
  (`libegacy` and the headers in `tools/build/cross-build/include`),
  with NetBSD's libnbcompat as a second model. The programs stay
  unaware of host differences.
- **Scope: FreeBSD's own code, and small permissive imports.**
  FreeBSD's own code in `bin/`, `sbin/`, `usr.bin/`, `usr.sbin/` and
  the parts of `lib/` they need is ported. From `contrib/`, a
  permissive import is included only if it provides a standard
  FreeBSD userland command and is small enough to build with the
  project's build infrastructure (awk from `contrib/one-true-awk`, bc
  from `contrib/bc`, and the like); each candidate is listed and
  decided one at a time. These are the versions a FreeBSD system
  runs. GNU diff3 (`contrib/diff`), which 15.2 builds by default, is
  included on the same terms for now (see "Licenses" below). Large
  projects with their own portable releases (OpenSSH, libarchive and
  others) stay with their upstreams. The size limit was dropped on
  2026-12-20; see "A userland that stands alone" below.
- **The toolchain is out of scope:** LLVM, clang, lld, lldb and the
  binutils replacements (LLVM's or elftoolchain's).
- **First targets: Fedora Linux on x86_64 and macOS on aarch64**
  (Apple Silicon). No other target is
  added until those two work (the next ones came on 2026-12-21; see
  "Phase 9 choices"). Candidates after that: Linux with
  musl, FreeBSD itself (where the native build is the control for
  the others), Android, other CPU architectures, the other BSDs.
  Windows comes last: GNU reaches Windows mostly through Cygwin or
  MSYS2, and the Cygwin DLL is LGPL, so a permissive Windows port
  would have to be native (mingw-w64), which is far more work.
- **Installation: without root or with it, in FreeBSD's layout.**
  Everything goes below one install root. The default is
  `$HOME/.local/mkfb`; any other directory, or the root of the
  system, can be chosen, the way GNU's tools can be installed either
  way. Inside the install root the layout is FreeBSD's wherever
  possible (`bin/`, `sbin/`, `usr/`, `etc/`). Man pages follow the
  same rule. The project is aimed at installs without root for
  now; programs that are bound to FreeBSD's kernel, or that only
  root can use, are not a priority (roadmap step 4 classifies them).
  The details are under "Install layout and versioning" below.
- **Versions follow FreeBSD's -RELEASE,** patch level included, so
  that there is no confusion about which FreeBSD release a package
  is.
- **Licenses: match FreeBSD's release.** The aim is a userland under
  permissive licenses, and the project's own code is BSD 2-clause.
  For 15.2, though, the project matches what FreeBSD 15.2-RELEASE
  has: where FreeBSD's default build has GPL
  code, it is built as FreeBSD builds it (GNU diff3; `MK_GNU_DIFF`
  defaults to `yes`); where FreeBSD's base lacks a tool, it stays
  missing. Programs are not swapped for license reasons, so
  FreeBSD's `WITHOUT_GNU_DIFF` switch, which would build the
  BSD-licensed `usr.bin/diff3`, is not used. The GPL code is cleaned
  up when the project moves to the next release in 2027. Until
  then, a release that contains GPL code carries the GPL's text in
  its notices file.
- **Licenses with an advertising clause are accepted** (the Caldera
  license on `usr.bin/diff/diffreg.c` and `usr.bin/diff3/diff3.c`,
  and files tagged BSD-4-Clause). They are permissive, and their
  terms are followed:
  - the notices in the source files stay unchanged, which using the
    sources unmodified already ensures;
  - every release includes a notices file with the license texts and
    the acknowledgements they require, and installs it with the
    programs, so that binary packages made from a release carry it;
  - the project's announcements and documentation that mention such a
    program carry its acknowledgement (for diff and diff3: "This
    product includes software developed or owned by Caldera
    International, Inc.");
  - the names of the copyright holders are not used to endorse
    mkfreebase.

  The Caldera license was accepted on 2026-12-19, and the
  BSD-4-Clause files with it.
- **What FreeBSD's base does not have is left to the host,** for
  example rcs, cvs, texinfo, groff and the gettext tools.
- **Ports come after the base groups, as a nice-to-have:** extend
  FreeBSD's ports so
  that they work on other systems, the way pkgsrc does. Nothing is
  designed, and nothing is started before the build infrastructure
  and the base groups (coreutils and the rest) are done.
- **Packages are grouped the way GNU's are** (a coreutils equivalent,
  a findutils equivalent, and so on), not one package per program.
- **Distribution:** versioned source releases. Homebrew, Termux,
  pkgsrc and distributions can package them; the project does not
  need to build binaries for each system.
- **Name: mkfreebase.** "FreeBSD" stays out of the name and of any
  logo, being a trademark of the FreeBSD Foundation; describing the
  source ("the FreeBSD userland, portable") is fine.
- **License: BSD 2-clause** for the project's own code. Imported code
  keeps its notices unchanged.
- **FreeBSD's sources are a git submodule,** `upstream/freebsd`,
  pinned to the release tag; `upstream/README` records the release
  and its commit. The repository uses SHA-1 object names, as
  FreeBSD's does, so that the submodule is possible. NetBSD's
  sources, the model for the build entry point, are not in git; a
  script fetches and verifies them (`reference/README`).
- **Bug for bug compatible with FreeBSD's release** (2026-12-19,
  after the model of CentOS and RHEL): every program
  behaves as it does on FreeBSD, bugs included. A bug that shows on
  FreeBSD is shipped as it is. A bug that FreeBSD's libc or kernel
  hides but a host exposes (`jot`, `notes/freebsd-cross-build.md`,
  section 5) is fixed so that the program behaves as on FreeBSD: in
  the compatibility library where possible, otherwise with a small,
  recorded patch. Reporting bugs to FreeBSD stays the owner's
  decision.
- **Imports decided on 2026-12-19:** bmake, byacc, flex, less, nvi,
  ee, mandoc, libxo, file, tnftp, netcat, bzip2, xz, unifdef, vis and
  unvis, and ts are included; bsddialog and telnet are included in a
  later group; ldns (drill, host), ncurses and the zstd command are
  left out (and included on 2026-12-20, with the next decision).
  tcsh was left out too and included on 2026-12-20 for
  compatibility, as FreeBSD's csh and its former
  default shell for root (coreutils group). The list with sizes and
  licenses is in `notes/userland.md`.
- **A userland that stands alone (2026-12-20):** mkfreebase
  should be able to be dropped on a system with no other userland,
  as BusyBox can, and give a productive system. The import rule in
  `CLAUDE.md` changed with it: imports that provide FreeBSD commands
  are included whatever their size. Included now: libarchive (tar,
  cpio, unzip, bsdcat), the ncurses programs (clear, reset, tset,
  tput, tic, infocmp, toe, tabs), ldns (host, drill), the zstd
  command, dma and OpenSSH. The rest of the comparison with BusyBox
  (FreeBSD's own copies of the host libraries, a static build, the
  tools that operate the kernel, strings and ar) is in Phase 10 of
  the roadmap, to be decided later.
- **Libraries the hosts also have** (ncurses, libedit, OpenSSL,
  liblzma, zlib, bzip2, libm, libcrypt and others) are linked from the
  host for now (2026-12-19). A library is revisited if a
  program does not work correctly with the host's copy.
- **The entry point is a POSIX sh script that may use `local`**, as
  NetBSD's `build.sh` does (2026-12-19). It checks its
  shell at start and re-runs itself under another shell when needed.
- **The compatibility library's feature tests are a sh script** that
  compiles and links small tests with the target compiler
  (2026-12-19), in place of FreeBSD's `grep` of the host's headers.
  No autoconf.
- **Include as much of the userland as possible** (2026-12-19),
  without the toolchain and without anything already ruled out. The
  programs first judged unclear (`ps`, `pkill`, `top`, `w`, `su`,
  `getfacl` and the others in `notes/userland.md`) are classed
  portable.
- **Installs without root** (2026-12-19): by default,
  files are installed with the ownership of the user who runs the
  install (FreeBSD's `INSTALL_AS_USER`) and no METALOG. An option
  (`-U`, as in NetBSD's `build.sh`) also writes a METALOG with the
  ownership and modes FreeBSD would use, for packagers (FreeBSD's
  `NO_ROOT`). Run as root, files get FreeBSD's real ownership;
  FreeBSD's group `wheel` is mapped to group 0 on Linux, which has
  no `wheel` group.
- **The entry point's interface** (2026-12-19):
  - targets are named by the compiler's target triple
    (`x86_64-linux-gnu`, `aarch64-apple-darwin`), with short aliases
    in a table (`linux-amd64`, `darwin-arm64`), as NetBSD's
    `build.sh` has aliases; the host is the default target;
  - options use NetBSD's letters where the meaning is the same
    (`-m`, `-a`, `-M`, `-D`, `-T`, `-U`, `-u`, `-j`, `-n`, `-V`,
    `-Z`), parsed with `getopts`, and `-p` for the install root;
  - the default object directory is `obj/<host>-<target>` in the
    checkout, ignored by git; `-M` puts it anywhere else.
- **Phase 5 decisions** (2026-12-19, on the open questions after
  Phase 4):
  - the approach is confirmed: Phase 5 goes on from the review of
    step 17 (`notes/coreutils-review.md`);
  - **tools for the tests:** FreeBSD's own programs that the tests
    call are built as a group of their own (`groups/testtools`) and
    installed below the test root only, and the tests run with
    FreeBSD's sh (`ATF_SHELL`, and for TAP and plain scripts with
    `#!/bin/sh`);
  - **stty on Linux:** the
    compatibility headers give FreeBSD's `CCTS_OFLOW` the value of
    Linux's `CRTSCTS` and `CRTS_IFLOW` a value of its own, which
    libmkfb's `tcsetattr` folds into `CRTSCTS` and `tcgetattr`
    reports back when `CRTSCTS` is set. Linux has one flag for both
    directions, so setting either sets both; `stty -a` shows both
    when either is set;
  - **kqueue on Linux:** libmkfb has an emulation of the kqueue
    filters the ported programs use (`EVFILT_READ`, `EVFILT_WRITE`
    and `EVFILT_VNODE`) on epoll and inotify, not a host library;
  - **birth time on Linux:** libmkfb's `stat` family reads it with
    `statx(2)`; where the file system has none, `st_birthtim` is
    `{-1, 0}`, FreeBSD's value for an unknown birth time;
  - **ACLs are left out of the first release** on both hosts;
  - **`HAVE_NBTOOL_CONFIG_H`** is defined only for the NetBSD-derived
    directories that need it (`lib/libnetbsd`, `usr.sbin/makefs`,
    `usr.sbin/nmtree`, `tools/build`);
  - **error messages are FreeBSD's on every host:** libmkfb has
    FreeBSD's message table (generated from `sys/sys/errno.h` and
    `lib/libc/gen/errlst.c`) and its own `strerror`, `strerror_r`,
    `perror` and err(3) family; an errno that FreeBSD does not have
    keeps the host's message.
  - **stdbuf is in the first coreutils release** (2026-12-19; an
    earlier proposal left it out). Its
    library, `lib/libstdbuf`, is the one FreeBSD library built shared
    and installed below the install root (`usr/lib/libstdbuf.so.1`,
    FreeBSD's layout), since stdbuf preloads it into the command it
    runs; every other FreeBSD library stays static and staged.
    stdbuf's source is unchanged: libmkfb's `putenv` for stdbuf alone
    moves FreeBSD's path `/usr/lib/libstdbuf.so` in `LD_PRELOAD`
    below the install root, and on macOS also sets
    `DYLD_INSERT_LIBRARIES`. On macOS, System Integrity Protection
    removes that variable for Apple's own programs (`/bin`,
    `/usr/bin`), so stdbuf changes the buffering of other programs
    only.
  - **Release signing key** (2026-12-19): releases are signed with
    a key made for the purpose, an ed25519 signing key, "Rob Musial
    (mkfreebase release signing)", fingerprint
    `777471B00DFAFC82DEE7BA654F37E16CE9DAD4D1`, expiring
    2028-12-19. Its public key is `release/signing-key.asc`.
  - **Releases are published on GitHub Releases** (2026-12-19): one
    release per group and version, tagged `<group>-<version>`
    (`coreutils-15.2`) at the commit the tarball was made from, with
    the tarball, the checksum file and the two signatures as assets.
- **Phase 6 choices** (2026-12-19 and 2026-12-20):
  - **the findutils group** is find, xargs, locate with its helpers
    and scripts (updatedb), and lsvfs, which updatedb runs to choose
    the file systems it indexes (`groups/findutils`);
  - **FreeBSD's own files below the install root:** a path that a
    program names in its own `pathnames.h`, or that a script names,
    is moved below the install root by a recorded patch that writes
    `@MKFB_ROOT@`, which `build.sh` replaces with the root (empty for
    `/`, where the file is FreeBSD's again). No compatibility header
    can stand in for a header included in quotes. 78 program
    directories have a `pathnames.h`; each is patched only where a
    path names one of FreeBSD's own files that the group installs;
  - **configuration files** (`CONFS`, which FreeBSD installs with
    `installconfig`) are installed when missing and never
    overwritten, as on a new FreeBSD system; with `-U` they are all
    installed into the staging directory;
  - **the project's own tests** (2026-12-20) are plain sh scripts
    whose output, error output and exit status are recorded on
    FreeBSD and compared on each host (`tests/README`), not ATF
    tests: what is checked is that the output matches FreeBSD's,
    which a recording states directly;
  - **the revision is the project's, not a group's:**
    `release/REVISION` is one number. Every group's tarball holds
    the same build infrastructure and compatibility library, so a
    fix there concerns them all, and releases of one revision come
    from one commit. A group first released at revision 1 is
    `<group>-15.2_1`;
  - **a release holds its own group's patches and test cases only**
    (`scripts/mkrelease.sh`): a patch for a file the tarball does
    not hold cannot apply;
  - **the order of the environment is left to the host's C
    library.** FreeBSD's `setenv(3)` puts a new variable first,
    glibc's last, so `env -i A=1 B=2 env` prints the two lines in
    the other order. Matching it would put FreeBSD's `getenv.c` in
    place of the host's `setenv`, `putenv` and `getenv` in every
    program, for an order that POSIX leaves open; a known
    difference instead (`notes/build-design.md`);
  - **`uname -i` and `uname -b` fail off FreeBSD:** they print
    FreeBSD's kernel identification and build id (`kern.ident`,
    `kern.build_id`), which the other kernels do not have, and an
    invented answer would be worse than the error;
  - **FreeBSD's `strtol(3)` family is matched on Linux:** errno is
    EINVAL when the string has no number, which FreeBSD's programs
    test (`compat/strtol.c`); macOS's does it already;
  - **a FreeBSD bug that crashes only off FreeBSD is patched:**
    `cut -b -n` (`patches/usr.bin/cut/cut.c.patch`), under the rule
    of 2026-12-19 that every program behaves as it does on FreeBSD.
    Nothing is sent to FreeBSD. The same holds for a bug that
    FreeBSD's malloc(3) hides by returning zeroed memory: rcorder's
    uninitialized `sequence` (`patches/sbin/rcorder/rcorder.c.patch`);
  - **the groups after findutils** (2026-12-20): textutils (grep,
    sed, awk, diff, GNU diff3 as FreeBSD builds it, patch, m4, ed and
    the smaller text filters, with `share/dict` for look),
    archivers (pax, gzip, bzip2, xz, compress) and miscutils (the
    remaining small general commands, FreeBSD's games among them,
    since the default build installs them). Each group file lists
    its directories and the ones left out with the reason;
  - **coreutils is a test requirement of every other group:** a
    group's tests run with the install root first in `PATH`, and
    FreeBSD's tests call cat, stat, tr, wc and timeout. A release of
    another group is tested with the coreutils release of the same
    revision installed first;
  - **a failed directory is built once more alone,** after the
    parallel pass, in the group's order: a directory that runs a
    program of the same group while it builds (fortune's data files
    need strfile) then finds it;
  - **FreeBSD's `/dev/stdin`, `/dev/stdout` and `/dev/stderr`:** on
    FreeBSD they are devfs character devices that duplicate the
    descriptor whatever it is open on. Linux reopens the file the
    descriptor names (a new offset, and a pipe or socket may not
    reopen), and macOS's stat(2) reports the underlying file; libmkfb
    gives FreeBSD's behaviour on both (`compat/devfd.c`,
    `compat/darwin_stat.c`), since compress, gzip and others name
    them;
  - **FreeBSD's qsort(3) on every host:** qsort is not stable, and
    programs print elements that compare equal in the order it
    leaves them; libmkfb has FreeBSD's (`compat/qsort.c`);
  - **perror(1) takes FreeBSD's error numbers,** as on FreeBSD, not
    the host's (`compat/override/compat/perror_errnum.h`);
  - **pwait is left out:** it waits for any process with kqueue's
    `EVFILT_PROC`, and Linux gives the exit status only of a child.
    It returns when the kernels can be matched;
  - **the groups after miscutils** (2026-12-20): devtools (lex,
    yacc, rpcgen, ctags, indent, dtc, the catalog and string tools,
    and FreeBSD's make with `share/mk`), editors (vi, ee, less, man
    and mandoc, grdc, resizewin), nettools (fetch, ftp, tftp, nc,
    finger, whois, getaddrinfo, tcpdchk and tcpdmatch), sysutils
    (image and file system tools, zic and zdump, bsdiff, chroot,
    mknod and the small administration tools that work on files) and
    commutils (mail, from, msgs, write, wall, last, lastlogin,
    logins, tip and cu, chat, ssh-copy-id). Each group file names
    what it leaves out and why.
    Left out across them at the time (the process tools, telnet and
    bsddialog came with "Choices for a userland that stands alone"):
    the programs that need FreeBSD's kernel
    interfaces (ps, ifconfig, mount, sysctl and the like); the
    imports the rule then excluded and the programs that need them
    (telnet and bsddialog need ncurses' terminfo library); the ELF
    tools elfdump, elfctl and brandelf, as toolchain; pwd_mkdb and
    pw, which rewrite FreeBSD's account databases; locale, localedef
    and iconv, which read and write the C library's own locale and
    converter data;
  - **FreeBSD's C locale on Linux:** every byte is a character in
    FreeBSD's C and POSIX locales (the "NONE" encoding); glibc's
    are ASCII and reject the bytes 0x80 to 0xff, so rev, expand,
    libmagic's regular expressions and others failed with "Illegal
    byte sequence" where FreeBSD reads the bytes. libmkfb's
    multibyte conversions behave as FreeBSD's in glibc's ASCII
    locale and are glibc's in every other (`compat/c_locale.c`);
  - **file uses FreeBSD's libmagic and magic database,** below the
    install root, not the host's libmagic, so that it names types as
    FreeBSD does. The data files (`FILES`) of a group's static
    libraries are installed; the libraries are not;
  - **FreeBSD's make** is installed as make and bmake, and reads
    the system makefiles of `share/mk` below the install root, as
    FreeBSD's reads `/usr/share/mk`;
  - **bspatch is built without its Capsicum sandbox**
    (`WITHOUT_CAPSICUM`, in its own source): it calls `cap_enter(2)`
    itself and exits when it fails, which it does on every host;
  - **FreeBSD's sh is in the coreutils group,** though GNU
    coreutils has no shell: it is the interpreter of FreeBSD's
    scripts in every group, and coreutils is the group all others
    require. Below an install root other than `/`, installed
    scripts that start with `#!/bin/sh` are given the root's sh, so
    they run with FreeBSD's shell as on FreeBSD; with the root `/`
    the line is FreeBSD's already;
  - **nc is built without IPsec** and FreeBSD's statistics library
    is not built (`WITHOUT_STATS`): both need kernel interfaces the
    hosts lack.
  - **more programs after the first groups** (2026-12-20), chosen by
    comparing what a FreeBSD 15.2 system installs in `/bin`,
    `/sbin`, `/usr/bin`, `/usr/sbin` and `/usr/libexec` with what the
    groups install: mtree (sysutils); tcpd and tftpd (nettools);
    talk, talkd and comsat (commutils). Not built by FreeBSD's
    default build, so left out: xopo, xohtml, xolint and vgrind. In
    FreeBSD's toolchain package, so left out with the toolchain: c89,
    c99 and lorder. Left out with FreeBSD's rc system: sysrc, which
    reads bsdconfig's libraries and `/etc/defaults/rc.conf`, service
    and periodic. The UFS tools were added later the same day (see
    "Choices for a userland that stands alone").
  - **FreeBSD's daemons that work without its kernel** (2026-12-20):
    cron with crontab, at with atrun, daemon and newsyslog
    (sysutils); inetd, fingerd and the line printer system, lpd with
    lpr, lpq, lprm, lpc, chkprintcap, pac, lptest, lp and the
    filters (nettools); csh (coreutils). What they needed:
    - libmkfb has pidfile(3) and flopen(3) (FreeBSD's own),
      funlinkat(2), kqueuex(2), and on Linux kqueue's `EVFILT_SIGNAL`
      (a signal handler that counts and writes to a pipe) and
      `EVFILT_TIMER` (timerfd);
    - realhostname(3) and `__ivaliduser_sa()` are libmkfb's own
      (`compat/realhostname.c`, `compat/ivaliduser.c`): FreeBSD's
      compare socket addresses by `sa_len`, which Linux lacks;
      trimdomain(3) is FreeBSD's;
    - inetd registers RPC services with rpcbind through libmkfb's
      getnetconfigent(3), rpcb_set(3) and rpcb_unset(3)
      (`compat/rpcb.c`), which send rpcbind's version 3 calls
      through its local socket, then over UDP, as FreeBSD's do;
      glibc has no RPC library and macOS only the older portmapper
      interface;
    - fingerd links FreeBSD's libblocklist, built with its own
      portability header;
    - newsyslog on Linux gets a glob_t with gl_matchc around glibc's
      glob(3) (`compat/override/compat/newsyslog_glob.h`);
    - cron, atrun and lock use OpenPAM functions; on Linux-PAM,
      `compat/include/linux/security/openpam.h` gives
      openpam_nullconv(3), openpam_free_envlist(3) and
      openpam_ttyconv(3), which is Linux-PAM's misc_conv(3);
    - at and atrun are compiled with `__FreeBSD__` defined, which
      selects FreeBSD's code in their sources (sendmail(8), the load
      limit per CPU); their other code is for older systems;
    - patches move their files below the install root (spools, pid
      files, configuration), and give inetd and lpd the address
      length from the address family where `sa_len` is missing.
    cron, crontab, at and atrun work only as root, as on FreeBSD,
    where crontab and at are setuid root. crontab is installed with
    the system immutable flag (`PRECIOUSPROG`), which only root may
    set; a user's install sets FreeBSD's `NO_FSCHG`
    (`mk/src.conf`). FreeBSD always builds cron and atrun with PAM;
    without PAM's headers they are left out. bootpd and bootpgw are
    left out: they set the kernel's ARP entries through the routing
    socket (`PF_ROUTE`), which Linux lacks.
  - **setusercontext(3) set no priority** (found 2026-12-20, fixed in
    libmkfb): login_class.c compares the class's priority, an
    `rlim_t`, with `PRIO_MIN`; FreeBSD's `rlim_t` is signed, the
    hosts' are unsigned, so every priority was taken for an idle
    one and failed. login_class.c is compiled with a signed `rlim_t`
    (`compat/override/compat/rlim_signed.h`).
- **PAM is a build option, as in FreeBSD** (2026-12-20). The feature
  tests look for PAM's headers (`security/pam_appl.h`: OpenPAM on
  macOS, pam-devel on Fedora); without them build.sh sets FreeBSD's
  `WITHOUT_PAM`, and a group's directories marked `PAM` are left
  out, as the OpenSSL ones are without OpenSSL. lock (miscutils),
  cron, atrun, su, login and passwd (sysutils) are marked: they build
  on macOS, and on Fedora once pam-devel is installed. The build does
  not require pam-devel.
- **Choices for a userland that stands alone** (2026-12-20 and
  2026-12-21):
  - **OpenSSH** (the ssh group) is built with FreeBSD's `config.h`,
    patched to include `compat/override/crypto/openssh/mkfb_openssh.h`,
    which turns off what the host lacks. Its configuration, host keys
    and helper programs are in `etc/ssh` and `usr/libexec` below the
    install root. ssh canonicalizes a host name without a dot before it
    looks in known_hosts, as FreeBSD's does (checked on the virtual
    machine). sshd runs without a sandbox: Capsicum's cap_enter(2)
    fails with ENOSYS, as on a FreeBSD kernel without Capsicum.
    Kerberos is off (`WITHOUT_KERBEROS` in `mk/src.conf`), so GSSAPI
    authentication is not built; FreeBSD's Heimdal is in Phase 10.
    ssh-sk-helper and security key support are left out: they use
    FreeBSD's libfido2 over its USB stack. OpenSSH, ldns and dma need
    OpenSSL's headers and are absent from a stock macOS build.
  - **the UFS tools** (sysutils) work on disk devices and image files;
    what needs FreeBSD's kernel with the file system mounted fails, as
    nmount(2) does (`compat/nmount.c`). newfs chooses the metadata
    check hashes by getosreldate(3), which is 0 off FreeBSD;
    `OSVERSION=1502000` gives 15.2's choice. fstyp is built without
    ZFS, and libgeom is not built (nothing calls it). restore's glob
    uses a shim (`compat/glob.c`) because FreeBSD's `GLOB_ALTDIRFUNC`
    callbacks see FreeBSD's dirent and stat.
  - **the process tools** (the procutils group: ps, pgrep and pkill,
    killall, w and uptime, top, limits) read the process table through
    FreeBSD's struct kinfo_proc, which `compat/kinfo_proc.c` fills
    from the host, with the part of libkvm they use (`compat/kvm.c`)
    and top's counters (`compat/vmstats.c`). The host does not give
    everything FreeBSD's kernel gives; the approximations are:
    priorities are mapped from the host's scheduler to FreeBSD's
    timesharing range; threads are counted but not listed (`-H`);
    %CPU is FreeBSD's decaying average computed from the CPU time and
    the age of the process; on Linux start times have the resolution
    of the clock tick (10 ms), so `pgrep -n` and `-o` cannot order
    two processes started in the same tick; on macOS the wait channel
    is "sleep" and the CPU a process last ran on is 0; the state of
    another user's process on macOS cannot be read and is shown as
    sleeping, as macOS's ps shows it. A Linux process is named after
    the file it executes (`/proc/PID/exe`), as FreeBSD names it, not
    after the path given to execve(2). There are no jails. pkill and
    pgrep accept Linux's process IDs above FreeBSD's 99999 in a pid
    file (a recorded patch). Fixed for every group on the way: NZERO
    is FreeBSD's 0; setrlimit(2) lowers a soft limit above the new
    hard limit as FreeBSD's kernel does; signal(3) accepts SIG_DFL
    for SIGKILL and SIGSTOP, which time(1) sets.
  - **the account tools** su, login and passwd (sysutils) are built
    with PAM where its headers are, and authenticate through the
    host's PAM services. Without root they are not setuid and refuse,
    as FreeBSD's do. passwd takes every user as local (recorded
    patch). FreeBSD's libbsm is built only where the host has none
    (Linux); macOS's own libbsm is linked there (`WITHOUT_MKFB_LIBBSM`
    from the feature tests).
  - **mailwrapper** (commutils) runs dma through FreeBSD's mailer.conf
    for dma, installed in `etc/mail` below the install root.
  - **left out, to Phase 10:**
    - the locale tools (locale, localedef, iconv, mkcsmapper, mkesdb):
      they read or write FreeBSD's libc locale and converter files,
      which the host's C library does not use, and iconv(1) depends
      on FreeBSD's iconv extensions (`__iconv`, `iconvctl`,
      `iconvlist`) and on its replacement of characters it cannot
      convert. Shipping FreeBSD's locale data below the install root
      would not change what the host's C library does.
    - the network-state tools netstat and sockstat: they read
      FreeBSD's kernel network state (the protocol control block
      lists in FreeBSD's structures, about forty statistics,
      FreeBSD's netlink routes,
      memstat, kernel symbols through libkvm). Emulating that from
      `/proc/net` and macOS's own structures is a compatibility layer
      the size of netstat.
    - pwait: the exit status of a process that is not a child, and
      `-r` (NOTE_REAP), have no counterpart on either host.
    - strings and ar, which FreeBSD builds from its ELF toolchain.
  - **dpv is not built,** as in FreeBSD's release: it and libdpv
    need GNU dialog and `MK_DIALOG`, which is off by default in 15.2
    (`share/mk/src.opts.mk`). bsddialog, its replacement, is built.
  - **Owners a Makefile names for its own files** (dump's
    `dumpdates` with the group `operator`, dma's configuration with
    `mail`) get the installing user's ownership in an install without
    root, as share/mk's default owners do; share/mk leaves them out
    of `INSTALL_AS_USER`, so FreeBSD's own install as a user fails on
    them (2026-12-21). As root on Linux, which has no group
    `operator`, group 0 stands for it, as for `wheel`.
  - **mtree writes FreeBSD's key names** (`sha256digest`,
    `ripemd160digest`): its header chooses them with `__FreeBSD__`,
    which is not defined off FreeBSD and which the project does not
    define, since the host's headers test it too; a recorded patch
    makes the choice for the installed programs (2026-12-21).
  - **sys_signame has NSIG entries** on every host, as FreeBSD's
    has, because programs read that many (killall's list of
    signals). Linux's real-time signals, which FreeBSD's table has no
    names for, get sig2str(3)'s names (`RTMIN+1`); `sys_nsig` and so
    sh's `kill -l` still list the named signals only (2026-12-21).
- **FreeBSD tests that are not built** are listed with their reasons
  in `tests/NOTBUILT` (2026-12-20): libexec/tftpd's, whose test
  program needs `sa_len` and pidfile(3), and whose cases run as root
  only.
- **Phase 9 choices** (2026-12-21):
  - **Test hosts for more systems are containers,** not virtual
    machines: Debian 13, Ubuntu 26.04 LTS, AlmaLinux 10 (a rebuild
    of Red Hat Enterprise Linux 10) and Alpine 3.25 run under Podman
    on an x86_64 Fedora host, with their own object directories.
    They start in seconds and build at the host's speed; what the
    build needs of the kernel is the host's in either case. aarch64
    is tested on a Fedora machine of that CPU.
  - **Cross builds stay on one system:** another CPU with the same
    kernel and C library (x86_64 Linux to aarch64 Linux). The build
    tools are built for the host in their own object directory; a
    directory's build-time helpers are built for the host through a
    second wrapper. Building for another system from Linux or macOS
    is not attempted. Tests of a cross build are refused.
  - **FreeBSD's m4, lex and sh are build tools,** with cap_mkdb,
    strfile and services_mkdb, instead of requiring the host's: two
    of the distributions lack m4 and lex, and the hosts' sh differ.
    No flex, bison or m4 package is needed on any host.
  - **musl is supported through libmkfb,** as the GNU C library is:
    a function or definition musl lacks is supplied where the
    feature tests find it missing, from FreeBSD's own libc source
    when one can be built unchanged (fstab.c, getttyent.c, rthdr.c,
    base64.c), otherwise as a small function of the project's
    (sigsetmask(), strptime_l(), the RPC database, rresvport_af(),
    rcmd()). Where musl's behaviour cannot be made FreeBSD's, the
    difference is recorded: glob(3) has no brace expansion, so
    `GLOB_BRACE` is 0; restore is not built, as its interactive mode
    needs `GLOB_ALTDIRFUNC`; rcmd() opens no second channel, which
    neither rdump nor rrestore asks for; innetgr() and the other
    netgroup functions find no netgroups. An invalid multibyte
    sequence read by the wide stdio sets the stream's error
    indicator through musl's FILE flags, as FreeBSD's does. xargs
    uses fork(2) instead of vfork(2) on musl, where err(3) in the
    vfork child corrupts the parent; vis(3) is FreeBSD's own, as
    musl has none. FreeBSD's awk is a build tool, as getconf's
    generator scripts need more than BusyBox's awk accepts.
  - **FreeBSD's C locale on musl** is made as on the GNU C library
    (compat/c_locale.c): setlocale(3) with an empty name gives a
    category that no variable names the C locale, where musl gives
    C.UTF-8; the bytes 0x80 to 0xff are the wide characters of the
    same value, with no character class and no case change. hexdump
    has a patch for musl's printf(3), which lacks the length
    modifier q (od); it uses j, as wide on every target.
  - **write(1) has a patch** (`patches/usr.bin/write`): it assigned
    to stdout, which musl declares const. It now moves the terminal
    onto descriptor 1 with dup2(2), on every host.
  - **A recorded case whose locale the host lacks is skipped,** and
    reported as skipped, instead of failing: what a locale means is
    the C library's, and a minimal system may have only `C.UTF-8`.
    musl has no list of locales and treats every one as UTF-8, so
    the cases run there.
  - **The build sets `_FORTIFY_SOURCE` to 0,** as FreeBSD's
    share/mk builds without it (`FORTIFY_SOURCE?= 0`). Ubuntu's and
    Alpine's compilers define it by default, and macOS's headers
    take it for 2 when it is not defined. With it, glibc turns
    syslog(3) into its checked function and bypasses
    tcp_wrappers' own (fakelog.c), so tcpdchk printed nothing, and
    macOS's `<string.h>` makes strlcpy(3) a macro, which the
    declarations in libdiff and lpr's ctlinfo.c do not survive.
  - **More of musl made FreeBSD's** (found in FreeBSD's tests on
    Alpine, each checked on FreeBSD 15.2):
    - execvp(3), execlp(3) and execvpe(3) are FreeBSD's
      (`lib/libc/gen/exec.c`, unchanged): a script without an
      interpreter line is run with sh, as on FreeBSD and the GNU C
      library; musl's fail with ENOEXEC, so env, nice, find -exec,
      xargs and the others could not run one;
    - realpath(3) is FreeBSD's (`lib/libc/stdlib/realpath.c`,
      unchanged), which leaves the path that failed in the caller's
      buffer; `readlink -f` prints it for a link to a missing file;
    - stdout is fully buffered from the start when it is not a
      terminal (`compat/stdout_fbf.c`). musl decides at the first
      write and until then writes at a newline, so a write error
      was lost to the programs that check fflush(3) alone (pwd,
      uniq, cmp to a closed pipe);
    - setlocale(3) fails for a name with a codeset other than
      UTF-8 (`de_DE.ISO8859-1`): musl has UTF-8 locales only and
      takes every name for one. The locale then stays the C locale,
      in which FreeBSD reads bytes, as on any host without that
      locale.
    Left as musl's: getcwd(3) fails above PATH_MAX, where sh's `cd`
    then warns; Alpine has `/bin/true`, not `/usr/bin/true`, and
    its `sleep` and `ps` are BusyBox's, which some of FreeBSD's
    tests run by path (pkill's run a link to `/bin/sleep` under
    another name, which BusyBox refuses).
  - **column has a patch** (`patches/usr.bin/column`): on a line
    that holds only separators, `column -t` read past the end of the
    line. FreeBSD's allocator leaves a null there; musl's leaves an
    older line, which was printed as a field. A FreeBSD bug that
    shows only off FreeBSD, so it is patched, on every host.
  - **Scripts run FreeBSD's programs below the install root:**
    zgrep and its links (zcat, bzcat, xzcat, lzcat, zstdcat), zless
    and its links (less, lesspipe.sh), lp (lpr), the script gzexe
    writes (tail, gzip and others) and man's zstdcat named them in
    `/usr/bin` and `/bin`, which below another root are the host's
    programs or none. Recorded patches with `@MKFB_ROOT@`, as for
    man and rot13 before. zgrep and man thus need the archivers
    group installed, as zdiff of archivers needs the diff of
    textutils; a group's tests are run with every group installed.
  - **which(1) is a test tool:** the tests of tar, cpio, unzip and
    bsdcat find their program with it, and AlmaLinux's minimal
    image has none.
- **BSD host choices** (2026-12-22, roadmap step 29; confirmed
  2026-12-23):
  - **The BSD test hosts are virtual machines,** as containers cannot
    run another kernel: FreeBSD 15.2, NetBSD 11.1 and OpenBSD 8.0 on
    amd64 under QEMU on the x86_64 workstation, and the same three on
    arm64 under KVM on the aarch64 Fedora host, one at a time.
  - **On FreeBSD nothing is emulated.** libmkfb has only `paths.h`
    (below the install root) and stdbuf's helper; the programs link
    the host's own libraries (libutil, libkvm, libjail, libgeom,
    libipsec, libbsdxml), and the configuration overrides are not
    applied, except those that put files below the install root.
    FreeBSD is the control for the other hosts.
  - **NetBSD and OpenBSD follow the Linux model:** FreeBSD's
    `<sys/sysctl.h>`, `<sys/proc.h>`, `struct statfs` and
    `<sys/cpuset.h>` are libmkfb's (the headers moved from
    `compat/include/linux` to `compat/include/common`, with a wrapper
    in each system's directory). The host's own process table,
    counters and file systems are read by one file per system,
    compiled with the host's headers alone (`-DMKFB_NATIVE`:
    `compat/netbsd_native.c`, `compat/openbsd_native.c`), which
    returns plain structures (`compat/bsd_native.h`), so that the
    host's and FreeBSD's definitions of the same names never meet.
  - **Host names that clash with FreeBSD's are renamed around
    `#include_next`:** a host declaration with FreeBSD's name and
    another type (closefrom, cgetent and the cget family, shquote on
    NetBSD; fflagstostr, strtofflags, cgetmatch, struct statfs,
    struct clockinfo and struct xucred on OpenBSD) is read under
    another name, and FreeBSD's is declared.
  - **FreeBSD's cross-build headers are used for every host but
    FreeBSD;** the project's own for NetBSD and OpenBSD are in
    `compat/cross-build/<os>`, after FreeBSD's common ones, and a
    `first` directory before them holds a header that must not be
    read there (OpenBSD's clang rejects the `#include_next(<...>)`
    form of FreeBSD's `sys/limits.h`). `compat/include/root` holds
    the headers that apply on FreeBSD too (`paths.h`).
  - **libmkfb is named twice when linking on NetBSD and OpenBSD**
    (`-lmkfb -legacy -lmkfb`): libegacy calls functions that libmkfb
    supplies there (secure_getenv(3)).
  - **`O_RESOLVE_BENEATH` and `AT_RESOLVE_BENEATH` are emulated on
    NetBSD and OpenBSD** (`compat/beneath_bsd.c`): the path is
    walked a component at a time from the directory descriptor, and
    an absolute path, a `..` above the start or an absolute symbolic
    link fails with EACCES, as on FreeBSD. It is not atomic against
    a concurrent rename, which FreeBSD's kernel is. A path that ends
    with a slash names a directory: a symbolic link there is followed,
    and anything but a directory fails with ENOTDIR.
  - **`SEEK_DATA` and `SEEK_HOLE` are emulated on NetBSD and
    OpenBSD** (`compat/seekhole.c`): a file is all data, with the one
    hole at its end, which is what FreeBSD reports on a file system
    without holes.
  - **OpenBSD's utmp files are read through FreeBSD's utmpx(3)**
    (`compat/utmpx_openbsd.c`): OpenBSD has no utmpx; the active
    sessions, the log and the last logins are translated from
    `/var/run/utmp`, `/var/log/wtmp` and `/var/log/lastlog` as they
    are read. pututxline(3) writes the records of time (date(1)),
    with the name `date` that OpenBSD's date(1) gives them, and takes
    a record out again that could not be written whole, as
    logwtmp(3) does; a session is OpenBSD's login(3) to record.
    setutxdb(3) opens the file itself and setutxent(3) goes back to
    the active sessions, as FreeBSD's do.
  - **The BIND 8 message parser is FreeBSD's on OpenBSD:**
    OpenBSD's `<arpa/nameser.h>` is BIND 4's; FreeBSD's is read after
    it, and libmkfb has FreeBSD's `ns_parse.c`, `ns_name.c` and
    `ns_netint.c` (dma(8) looks up mail exchangers with them).
  - **iconv(3) on OpenBSD is the host's libiconv package:** OpenBSD's
    base system has none, and FreeBSD's C library's (Citrus) is too
    large to carry. Only the programs that call it (csh, vi, calendar,
    fstyp) depend on the library (`--as-needed`). It is a host
    requirement there, as PAM's headers are an option on Linux.
  - **LibreSSL is OpenBSD's OpenSSL:** ldns is built without DANE
    and Ed448, which LibreSSL lacks, as ldns's configure would build
    it; OpenSSH uses LibreSSL's names for the cipher IV functions.
  - **FreeBSD's `strtol(3)` family is matched on NetBSD and
    OpenBSD,** as on Linux (`compat/strtol.c`): EINVAL when the
    string has no number.
  - **setresuid(2) and setresgid(2) on NetBSD** are libmkfb's
    (`compat/setresuid.c`). With all three IDs the same, which is how
    OpenSSH, traceroute6 and bsdlabel give up a privilege, they call
    setuid(2) or setgid(2), which set the real, effective and saved
    ID. setreuid(2) sets the saved ID only when it changes the real
    one, so a set-user-ID program that dropped to its real ID through
    it kept the saved ID and could take the privilege back (found in
    the audit of 2026-12-22, and seen on NetBSD 11.1). Any other
    request goes to setreuid(2) when its rule gives what was asked
    for, and fails with EPERM when it does not.
  - **The chflags(2) family refuses a flag that FreeBSD enforces
    and the host lacks** on NetBSD and OpenBSD (`compat/chflagsat.c`,
    EOPNOTSUPP, as FreeBSD's on a file system without the flag).
    Their file systems store any bit, so `chflags uunlink` succeeded
    and ls(1) showed a flag that protected nothing. The flags that
    FreeBSD's UFS only stores (`uarch`, `uhidden`, `uoffline`,
    `urdonly`, `ureparse`, `usparse`, `usystem`) are passed on and
    stored, as on FreeBSD; ls's `o_flag` test sets `uarch`.
  - **The process table on NetBSD and OpenBSD, as FreeBSD gives it**
    (`compat/kinfo_proc.c` and the native files): the effective group
    is the first of `ki_groups`, before the supplementary ones; nice
    values are taken from the kernel's, which are 20 higher
    (`NZERO` is FreeBSD's 0 in the programs' `<limits.h>`); OpenBSD's
    kernel threads are listed (`KERN_PROC_KTHREAD`), as FreeBSD lists
    its kernel processes; OpenBSD's time in core, which its kernel no
    longer counts and without which ps(1) shows no share of the
    processor, is the age of the process, as on Linux and macOS; an
    empty argument does not end a process's arguments; and
    `hw.machine_arch` (`uname -p`) is the host's `MACHINE_ARCH`
    (`aarch64` on NetBSD's evbarm).
  - **kvm_getprocs(3) fails with ESRCH for a process that does not
    exist,** on every host, as FreeBSD's does (`compat/kvm.c`):
    pgrep -F reports it, and ps -p ignores it.
  - **`DIOCGFWHEADS` has a number of its own on NetBSD:** FreeBSD's
    131 is NetBSD's `DIOCMWEDGES`, which succeeds and looks for
    wedges on a disk opened for writing.
  - **mkimg has a patch** (`patches/usr.bin/mkimg/uuid.c.patch`): its
    UUID generator was defined for FreeBSD and Linux and declared
    everywhere, so the link failed on the other BSDs; the portable
    generator is used everywhere but macOS.
  - **date and hexdump have a patch each for OpenBSD:** OpenBSD's
    printf(3) aborts the program on `%n` and has no `%C`. date(1)
    measured a format's length with `%n` in asprintf(3)
    (`patches/bin/date/date.c.patch`, which computes it with
    strlen(3)); hexdump(1), and so od(1), printed wide characters
    with `%C` (`patches/usr.bin/hexdump/conv.c.patch`, which uses the
    equivalent `%lc`). Both changes behave the same on every host.
  - **FreeBSD's mkstemp(3) family is libmkfb's on OpenBSD,** as on
    Linux: OpenBSD's fails with EINVAL unless the template ends in
    six X's, and mktemp(1) relies on FreeBSD's accepting any number.
  - **FreeBSD's libcrypt is built for OpenBSD:** OpenBSD's crypt(3)
    has bcrypt only, and enigma(1) asks for DES. The stage gets
    FreeBSD's `lib/libcrypt` with its DES and Blowfish code, as it
    gets libedit or libzstd where the host has none, and the programs
    that use crypt(3) link it.
  - **OpenSSH builds its own getrrsetbyname(3) on OpenBSD,** on ldns,
    as on FreeBSD; OpenBSD's own, and its structures, are read under
    other names (`compat/include/openbsd/netdb.h`).
  - **diff does not call pledge(2) on OpenBSD:** FreeBSD's diff.c
    calls it there with the promise `tmppath`, which OpenBSD has
    removed, so the call fails. diff runs without it, as on FreeBSD
    (`MKFB_NO_PLEDGE`, `compat/include/openbsd/unistd.h`). bc's calls
    are kept up to date by bc's author and stay.
  - **NetBSD's ctype(3) behaves as FreeBSD's:** NetBSD's functions
    fault on a negative argument other than EOF, on purpose, and
    FreeBSD's programs pass plain chars (awk crashed on a byte above
    0x7f). `compat/include/netbsd/ctype.h` returns false for a
    negative value, and toupper(3) and tolower(3) return it
    unchanged, as FreeBSD's do.
  - **iconv_open(3) takes FreeBSD's empty name on NetBSD** for the
    codeset of the current locale (fstyp(8) passes it;
    `compat/iconv_netbsd.c`).
  - **open(2) with `O_NOFOLLOW` fails with FreeBSD's EMLINK on a
    symbolic link** on NetBSD (EFTYPE there) and OpenBSD (ELOOP), as
    already on Linux and macOS (`compat/beneath_bsd.c`); cmp(1) -h
    relies on it.
  - **realpath(3) on OpenBSD is FreeBSD's,** as on musl: OpenBSD's
    leaves the buffer unset when it fails, and readlink -f prints
    nothing for a link to a missing file (`compat/mkfb_realpath.c`).
  - **vfork(2) keeps its name on NetBSD:** NetBSD's `<unistd.h>`
    renames vfork to `__vfork14` in its declaration, so a program's
    `#define vfork fork` (tcsh's) would declare fork under the
    renamed symbol; libmkfb's `<unistd.h>` hides the macro while the
    host's header is read.
  - **Left as the host's:** `read(2)` of a directory returns its raw
    entries on NetBSD (FreeBSD's kernel fails with EISDIR), so
    `cat dir` prints them; NetBSD's base has ftpd, which FreeBSD 15
    removed, so tcpdchk finds the program its test expects to be
    missing; OpenBSD's malloc(3) cannot report a block's size, so
    malloc_usable_size(3) answers 0, which dma, its one caller, treats
    as an empty buffer; `O_SEARCH` is `O_RDONLY` on OpenBSD and
    `O_DIRECT` does nothing there; OpenBSD's base has ftpd too, for
    tcpdchk; OpenBSD's localtime(3) reads no `TZ` file outside
    `/usr/share/zoneinfo`, so zdump(8) shows UTC for a zone that
    zic(8) wrote elsewhere; OpenBSD has no PAM, so the programs built
    with it (login, su, passwd, lock, cron, atrun) are left out, as
    on a Linux host without PAM's headers.
- **LLM-assisted commits stay marked.** Every commit made with LLM
  assistance carries a `Co-Authored-By` trailer naming the model.
  See "FreeBSD and LLM-assisted work".

## Build design (roadmap step 6, 2026-12-19)

The design as built in Phases 1 to 4; the details and the reasons
are in `notes/build-design.md`, the results in
`notes/coreutils-review.md`.

- **One entry point, `build.sh`,** with operations (`tools`,
  `stage`, `build`, `install`, `tests`, `test`, `check-patches` and
  others) and the options decided earlier. bmake 20251111 is built
  from `contrib/bmake` on every host; the host's bmake is not used.
- **FreeBSD's `share/mk` is hooked through `mk/`,** ahead of it in
  bmake's search path, as `tools/build/mk` does: `mk/bsd.prog.mk` and
  `mk/bsd.lib.mk` include FreeBSD's and add the project's settings
  before and after. No FreeBSD Makefile is changed, and
  `BOOTSTRAPPING` is not set.
- **FreeBSD's libraries are built static into a stage directory**
  and never installed: libegacy from `tools/build`, libmkfb, and the
  group's libraries (libsbuf, libxo). Installed programs link them
  statically and the host's C library dynamically. The exception is
  a library that programs load at run time, `libstdbuf` (see "Phase
  5 decisions").
- **FreeBSD's `install`, `mtree`, `yacc`, `mktemp` and `gencat` are
  build tools,** built first, as FreeBSD's bootstrap does.
  Directories come from `etc/mtree/BSD.*.dist`.
- **The compatibility library, libmkfb,** prefers FreeBSD's own
  sources compiled unchanged (fts, pwcache, login_cap, mktemp and
  others), then headers that add to the host's with
  `#include_next`, then the project's own functions, each behind a
  feature test of `compat/tests.sh`. Host functions whose behaviour
  must differ are renamed to libmkfb's in the headers (`statfs`,
  `getpwnam`, `strftime`, the wide stdio functions on glibc).
- **Casper is left out** by building with `WITH_CASPER` undefined,
  which FreeBSD's headers support with inline fallbacks; the
  programs behave the same without the sandbox.
- **Build options follow the host where FreeBSD has an option for
  it:** `WITHOUT_OPENSSL` where the host has no OpenSSL headers
  (stock macOS; factor is then built as FreeBSD builds it without
  OpenSSL). Audit is built as FreeBSD builds it (`id -A`); on Linux
  the audit calls fail with ENOSYS, as on a FreeBSD kernel without
  `options AUDIT` (changed 2026-12-20, when the outputs recorded on
  FreeBSD showed `id`'s usage message differing).
- **Patches** live in `patches/<dir>/<file>.patch` and are applied to
  a copy in the object directory, never to the FreeBSD tree.
- **Paths compiled into the programs** that name FreeBSD's own
  programs point into the install root (`_PATH_CP` and `_PATH_RM` so
  far); the host's system paths stay the host's.
- **Tests** run with a project runner, `scripts/tests.sh`, that
  reads the Kyuafiles; Kyua is not built.
- **`usr.bin/w` and `uptime` move out of the coreutils group** to the
  group of ps and top, as they read the process table through
  libkvm.
- **stty was left out on Linux** in Phase 4, until its flow-control
  flags had a mapping. It builds since Phase 5 (see "Phase 5
  decisions").

## Install layout and versioning

Decided on 2026-12-19: the default install root is
`$HOME/.local/mkfb`, and FreeBSD's patch levels are followed. Points
3, 4 and 6 are design notes for roadmap steps 6 and 8.

1. **One setting, the install root.** Everything is installed below
   it exactly where FreeBSD's Makefiles put it: `bin/`, `sbin/`,
   `usr/bin/`, `usr/sbin/`, `usr/libexec/`, `usr/lib/`,
   `usr/share/man/`, `etc/`. This is what FreeBSD's `DESTDIR` does,
   so no Makefile and no `share/mk` file changes (`notes/facts.md`,
   "Installing").
2. **Which root.** The default is `$HOME/.local/mkfb`, which gives
   `$HOME/.local/mkfb/bin`, `sbin`, `usr/bin`, `usr/sbin`,
   `usr/share/man` and `etc` below it. Any other directory works the
   same way. The root of the system (`/`) is possible for a system
   built on mkfreebase, but it replaces the host's own tools, so the
   build should refuse it unless it is asked for explicitly.
3. **Without root,** files are installed with the ownership of the
   user who runs the build. FreeBSD's `share/mk` has the option
   `INSTALL_AS_USER` for this.
4. **The user's environment:** `PATH` gets `<root>/bin`,
   `<root>/sbin`, `<root>/usr/bin` and `<root>/usr/sbin`; `MANPATH`
   gets `<root>/usr/share/man`.
5. **Man pages:** FreeBSD's mdoc pages, installed where and how
   FreeBSD installs them (`usr/share/man/man1` and so on, compressed
   with gzip unless `MK_MANCOMPRESS` is `no`). The host's `man` reads
   them through `MANPATH`.
6. **The cost of this layout:** paths compiled into the programs
   name the real root, not the install root. `bin/mv/mv.c`, for
   one, runs `_PATH_CP` and `_PATH_RM` (`/bin/cp`, `/bin/rm`) to
   move a directory to another file system; with an install root
   other than `/` that would run the host's `cp` and `rm`. Such
   paths have to be redirected to the install root: in the
   compatibility headers where the source uses a `_PATH_*` constant,
   with a patch where it uses a literal string. Part of roadmap
   step 6.
7. **Versions:** a package made from FreeBSD 15.2-RELEASE has the
   version `15.2`, and one made from a patch level carries the patch
   level without a hyphen: `15.2p1` for 15.2-RELEASE-p1, and so on.
   A second mkfreebase release on the same FreeBSD version takes the
   suffix FreeBSD's ports use for a port revision: `_1`, then `_2`
   and so on (`15.2_1`, `15.2p1_1`). As in the ports, the count
   starts again when the FreeBSD version or patch level changes. A
   version has no hyphen because `pkg` and similar tools take the
   last hyphen in a package name as the start of the version.
   Decided on 2026-12-19. Checked 2026-12-20 with
   `pkg version -t` (pkg 2.9.2 on 15.2-RELEASE): `15.2` < `15.2_1`
   < `15.2_9` < `15.2p1` < `15.2p1_1` < `15.2p2` < `15.2p10` <
   `15.3`, the order upgrades need.

## FreeBSD and LLM-assisted work

Checked on 2026-12-19. Roadmap step 5 follows this up.

- **NetBSD** forbids it. Its commit guidelines
  (`https://www.netbsd.org/developers/commit-guidelines.html`) say:
  "Code generated by a large language model or similar technology,
  such as GitHub/Microsoft's Copilot, OpenAI's ChatGPT, or
  Facebook/Meta's Code Llama, is presumed to be tainted code, and
  must not be committed without prior written approval by core."
- **FreeBSD has no adopted policy.** Its status report for the third
  quarter of 2026
  (`https://www.freebsd.org/status/report-2026-07-2026-09/`) says:
  - an AI working group is drafting a policy, with final reports
    expected in the fourth quarter of 2026;
  - in a developer survey with 140 responses, 88% wanted a policy
    (49% a formal one, 39% light guidance);
  - on AI-assisted code, 35% would accept it with disclosure, 25%
    with stricter review, 22% would treat it like any other code,
    and 16% would reject it;
  - the safeguards asked for were human review (78%), disclosure
    (69%), documentation of provenance or licensing (47%) and
    testing (39%);
  - meanwhile an NFS server "created via generative AI" is kept out
    of the tree as an unofficial port.
- A draft from 2025 (`https://reviews.freebsd.org/D50650`) would have
  forbidden LLM-generated material in FreeBSD.
- **The risk:** the adopted policy may reject LLM-generated code.
  mkfreebase would then remain a separate downstream project, and
  anything offered to FreeBSD would have to be written by a person.
  The risk was accepted on 2026-12-19.
- **Roadmap step 5 was closed on 2026-12-19:** the developer
  survey is enough while nothing is sent to FreeBSD. In it, 82% of
  the 140 respondents would accept AI-assisted code in some form
  (35% with disclosure, 25% with stricter review, 22% like any other
  code). Before anything is offered to FreeBSD, the policy FreeBSD
  has adopted by then must be read and followed.
- **What the project does meanwhile:** it marks every LLM-assisted
  commit, records the provenance of every import, and sends nothing
  to FreeBSD unless the owner asks.

## Turned down

- **NetBSD as the upstream.** This was the plan until 2026-12-19,
  with FreeBSD's versions filling in where NetBSD has only GPL code.
  It was dropped for two reasons: under NetBSD's rule on
  LLM-generated code (above), nothing made here with LLM assistance
  could enter NetBSD's tree without written approval by its core
  group; and the GPL gaps needed a second upstream. What NetBSD does
  better: its build
  infrastructure is designed for other hosts (`build.sh` builds
  NetBSD's tools on Linux and macOS on top of libnbcompat), and its
  major releases are years apart. `build.sh` stays the model for the
  entry point.
- **A separate, portable set of make files** around FreeBSD's
  Makefiles, as pkgsrc's bootstrap-mk-files is, or wrapper Makefiles
  as in NetBSD's `tools/Makefile.host`. FreeBSD's own `share/mk` is
  used instead, so that nothing of FreeBSD's build is replaced.
- **Rewriting the Makefiles for another build system** (meson,
  autoconf). It would mean maintaining a second build description
  for every program.
- **Building a cross compiler,** as NetBSD's `build.sh` does. It
  would mean building LLVM or GCC inside the project, which the
  toolchain decision rules out.
- **Committing the source trees as plain files,** which a SHA-256
  repository would need, since it cannot hold a SHA-1 submodule. A
  checkout would be 5 GB.
- **OpenBSD as the upstream.** The cleanest code and a proven porting
  model (OpenSSH portable, OpenNTPD), but the fewest features, and
  its tools use `pledge` and `unveil` throughout.

## Open questions

None. The eight questions from Phases 1 to 4 were decided on
2026-12-19 ("Phase 5 decisions" under "Decisions"); the later ones
are recorded under "Phase 6 choices" and "Choices for a userland that
stands alone".

## Prior art to study

- **FreeBSD's own cross-build support** (`tools/build/` in the
  FreeBSD tree): builds the bootstrap tools of a FreeBSD build on
  Linux and macOS. The closest starting point; details in
  `notes/facts.md`.
- **NetBSD's `build.sh`, `tools/` and libnbcompat**
  (`reference/netbsd/11.1/src`): the model for the entry point, and
  an example of building unchanged Makefiles for a foreign host.
- **chimerautils** (Chimera Linux): FreeBSD's userland ported to
  Linux with meson builds, refreshed from FreeBSD releases. Linux
  only. It shows which FreeBSD programs port with what changes, and
  the cost of a second build description.
- **pkgsrc:** `pkgtools/libnbcompat` (libnbcompat-20251029),
  `textproc/nbsed` (nbsed-20240312) and `devel/nbpatch`
  (nbpatch-20151107) are NetBSD base code packaged portably, and
  `pkgtools/bootstrap-mk-files` (20250601) is a portable `share/mk`
  with per-system files (`Linux.sys.mk`, `Darwin.bsd.lib.mk` and
  others). Versions as of the `pkgsrc-2026Q3` branch
  (`https://github.com/NetBSD/pkgsrc`); pkgsrc is not in this
  repository.
- **lobase:** OpenBSD's userland ported to Linux.
- **OpenBSD's portable projects:** upstream code untouched, plus a
  compatibility layer and build glue.
