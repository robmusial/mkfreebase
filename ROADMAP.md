# Roadmap

The steps from planning to the first release and after it, in order.
Each step ends with a condition that says when it is done.
`notes/decisions.md` records the decisions and the open questions,
`notes/facts.md` the facts the steps confirm.

## Current state (2026-12-23)

- Done: Phases 0 to 6 (steps 1 to 22), and of Phase 9 the cross
  builds (step 28), Linux with musl and other distributions, and
  FreeBSD, NetBSD and OpenBSD as hosts (part of step 29). Phase 7,
  the ports, and Phase 8 come next.
- Phase 9 (2026-12-22): every group builds and installs on FreeBSD
  15.2, NetBSD 11.1 and OpenBSD 8.0, on amd64 and on arm64 (on
  OpenBSD without the PAM programs), and the recorded cases pass but
  for host differences (`notes/platforms.md`, "BSD hosts"). An
  audit of that work found errors in the compatibility library
  (among them setresuid(2) on NetBSD, which left the saved user ID
  in place, and the process table on OpenBSD, which showed every
  process as root's); they are corrected.
- Phase 9 (2026-12-21): every group builds and installs, and every
  case recorded on FreeBSD passes, on Fedora on x86_64 and on
  aarch64, Debian 13, Ubuntu 26.04 LTS, AlmaLinux 10 (for Red Hat
  Enterprise Linux 10) and Alpine Linux 3.25 with musl
  (`notes/platforms.md`, except man(1)'s case on Alpine, which has
  no locale(1)). A cross build on x86_64 Fedora for aarch64 runs on
  aarch64 Fedora. macOS on aarch64 builds and passes as at revision
  4 with the Phase 9 changes.
- Twelve groups build from the FreeBSD 15.2 sources on Fedora and
  macOS and install below `$HOME/.local/mkfb`: coreutils, findutils,
  textutils, archivers, miscutils, devtools, editors, nettools,
  sysutils, commutils, ssh and procutils: 282 directories on Fedora
  and 270 on macOS, besides the static libraries they link. macOS
  has no OpenSSL headers, so OpenSSH, ldns (host, drill), dma and
  telnet's encryption are left out there, as in FreeBSD's
  WITHOUT_OPENSSL build; Fedora without pam-devel leaves out the
  programs that need PAM (see below). They pass FreeBSD's tests
  except for cases that need FreeBSD's kernel, file systems or C
  library, and all of the project's cases recorded on FreeBSD
  (`notes/<group>-review.md`, `tests/README`).
- Releases, signed with the release signing key and published on
  the repository's GitHub Releases:
  - `coreutils-15.2` (2026-12-19), then `coreutils-15.2_1`
    (2026-12-20);
  - `findutils-15.2_1` (2026-12-20);
  - revision 2 of ten groups (2026-12-20): `<group>-15.2_2`;
  - revision 3 of ten groups (2026-12-20): `<group>-15.2_3`;
  - revision 4 of all twelve groups (2026-12-21): `<group>-15.2_4`,
    each built and tested from its tarball alone on both hosts.
  - revision 5 of all twelve groups (2026-12-21): `<group>-15.2_5`,
    with the Phase 9 changes, each built and tested from its tarball
    alone on Fedora on x86_64 and aarch64, macOS and Alpine
    (`notes/platforms.md`).
  - revision 6 of all twelve groups (2026-12-23): `<group>-15.2_6`,
    with FreeBSD, NetBSD and OpenBSD as hosts and the corrections
    of the audit, each built and tested from its tarball alone on
    Fedora on x86_64 and aarch64, macOS, Alpine, FreeBSD, NetBSD and
    OpenBSD on amd64, and FreeBSD on arm64 (`notes/platforms.md`).
- A FreeBSD virtual machine on 15.2-RELEASE records FreeBSD's
  behaviour for the project's test cases (`tests/README`).
- PAM is a build option, as in FreeBSD: lock, cron, atrun, su, login
  and passwd are built where PAM's headers are (macOS; Fedora with
  pam-devel), and the build does not require them
  (`notes/decisions.md`, "Phase 6 choices").
- Added in revision 3 (2026-12-20): csh (tcsh), cron with
  crontab, at with atrun, daemon, newsyslog, inetd, fingerd and the
  line printer system (lpd and the rest).
- Added for revision 4 (2026-12-21), for a userland that stands
  alone (`notes/decisions.md`, "Choices for a userland that stands
  alone"): OpenSSH (the ssh group); libarchive's tar, cpio, unzip and
  bsdcat; the zstd command; the ncurses programs; ldns's host and
  drill; dma with mailwrapper; telnet and bsddialog; the UFS tools
  with dump and restore; the process tools (ps, pgrep, pkill,
  killall, top, w, uptime, limits; the procutils group); su, login
  and passwd.
- Left for Phase 10 (items 36 to 39): the locale tools, netstat and
  sockstat, pwait and Kerberos. bootpd is left out: it needs
  FreeBSD's routing socket.

## First milestone

Build the coreutils-equivalent group from an unmodified FreeBSD
release, with FreeBSD's own Makefiles and `share/mk` under bmake, on
the two first targets:

- Fedora Linux on x86_64;
- macOS on aarch64 (Apple Silicon).

FreeBSD's own tests for those programs should pass. If that works
with a small patch set, the approach holds and the rest is volume. If
the patch set is large, that shows before hundreds of programs depend
on it.

## Phase 0: sources and facts

1. **Get the sources.** FreeBSD's newest release as the git submodule
   `upstream/freebsd`, and NetBSD's release sources, the model for
   the build entry point, fetched into `reference/` by a script.
   Done when: the submodule is pinned to the release tag, with the
   origin of both trees recorded in `upstream/README` and
   `reference/README`. Done 2026-12-19 (FreeBSD 15.2.0, NetBSD
   11.1).
2. **Study FreeBSD's support for building on other hosts:**
   `tools/build/make.py`, `tools/build/Makefile` (`libegacy`),
   `tools/build/cross-build/`, the `legacy` and `bootstrap-tools`
   stages of `Makefile.inc1`, and the `share/mk` files a program
   build goes through (`bsd.prog.mk`, `src.sys.mk`, `src.opts.mk`,
   `src.libnames.mk`). Run it on the Fedora workstation as far as the
   bootstrap tools.
   Done when: the notes say which programs already build on Linux and
   macOS, how one program is built outside of `buildworld`, and what
   the compatibility code covers and lacks.
   Done 2026-12-19: `notes/freebsd-cross-build.md`. Run on Fedora;
   macOS from the sources and FreeBSD's CI only, to be run in steps
   10 to 12.
3. **Study NetBSD's model** in `reference/netbsd/11.1/src`:
   `build.sh`, `tools/`, `tools/Makefile.host`, the `HOST_*`
   variables and `tools/compat` (libnbcompat).
   Done when: the notes say which parts of that design mkfreebase
   takes over for its entry point and which it leaves (building a
   toolchain, wrapper Makefiles).
   Done 2026-12-19: `notes/netbsd-build-sh.md`.
4. **Classify the userland.** For every program directory in `bin/`,
   `sbin/`, `usr.bin/` and `usr.sbin/`, and for the programs under
   `gnu/` and `cddl/`, record one of: portable; bound to FreeBSD's
   kernel or to root; toolchain; an import from `contrib/` (with its
   size, decided under the rule for small imports). Record the
   license where it is not a permissive one (GPL, CDDL), and the
   FreeBSD-only libraries each program needs (libutil, libxo,
   libcasper and others).
   Done when: every program directory has a class, and each import
   has a recorded decision.
   Classes done 2026-12-19: `notes/userland.md`,
   `notes/userland-classes.tsv`, `notes/userland-15.2.tsv`, made with
   `scripts/survey-userland.sh`. The import decisions were made on
   2026-12-19.
5. **Follow FreeBSD's policy on LLM-assisted contributions.** The AI
   working group's final reports were expected in the fourth quarter
   of 2026. Read each status report and the committer's guide for
   it.
   Done when: the adopted policy is recorded in `notes/decisions.md`
   and the rules in `CLAUDE.md` follow it.
   Done 2026-12-19 by decision: FreeBSD has no adopted
   policy yet, the developer survey is enough for now, and nothing is
   sent to FreeBSD yet. Read the adopted policy before anything is
   offered to FreeBSD (step 27).

## Phase 1: decisions before code

6. **Design the build infrastructure** on FreeBSD's own `share/mk`:
   the entry point (in the role of NetBSD's `build.sh`); how the
   project's additions hook into `share/mk` without changing
   FreeBSD's files; native builds with the host's compiler, and cross
   builds with an installed cross compiler; where the compatibility
   library starts (`libegacy` and the cross-build headers); how
   paths compiled into the programs follow the install root.
   Done when: the design and its reasons are in `notes/decisions.md`.
   Done 2026-12-19: "Build design" in `notes/decisions.md`, with the
   details in `notes/build-design.md`. Cross builds are refused until
   step 28.
7. **Package groups:** which programs form the coreutils equivalent,
   then the other groups.
   Done when: the coreutils group's program list is fixed.
   Done 2026-12-19: `groups/coreutils`, 76 program directories and
   two libraries. `w` and `uptime` move to the group of ps and top.
   Since Phase 5 stdbuf and its library are in the group as well.
8. **Install layout and versioning.** Decided: one install root, by
   default `$HOME/.local/mkfb`, with FreeBSD's layout inside;
   versions follow FreeBSD's -RELEASE and its patch levels, with a
   port-revision suffix (`15.2_1`) for the project's own revisions.
   See "Install layout and versioning" in `notes/decisions.md`.
   Done when: the layout is part of the build design (step 6).
   Done 2026-12-19 (`notes/build-design.md`, "Installing").
9. **Test strategy:** how FreeBSD's tests (the `tests` directory of
   each program; ATF, TAP and plain tests run by Kyua) run on
   another host against the built programs.
   Done when: one FreeBSD test program runs on Fedora against a
   binary built there.
   Done 2026-12-19: FreeBSD's ATF is built into a test root, and
   `scripts/tests.sh` runs ATF, TAP and plain test programs from the
   Kyuafiles as Kyua would. Kyua itself is not built.

## Phase 2: build environment

10. **Test hosts:** a Fedora workstation (x86_64) and a MacBook
    (aarch64).
    Done when: each host has a C compiler and the checkout with its
    submodule.
    Done 2026-12-19: GCC on Fedora, Apple's clang on the Mac.
11. **bmake on both hosts:** built from FreeBSD's `contrib/bmake` as
    `tools/build/make.py` does it, or the host's or pkgsrc's bmake.
    Choose one and document the bootstrap.
    Done when: the same bmake version runs on both hosts.
    Done 2026-12-19: bmake 20251111 from `contrib/bmake`, built by
    `build.sh` on both hosts (`notes/build-design.md`, "bmake").

## Phase 3: the portable build

12. **First program:** build `bin/echo` from the unmodified FreeBSD
    Makefile on both hosts.
    Done when: `echo` builds and installs below `$HOME/.local/mkfb`
    on both hosts.
    Done 2026-12-19.
13. **Compatibility library:** start from what step 6 chose; add
    functions and headers only as programs need them; keep a record
    of each host difference it covers.
    Done when: `cat`, `ls` and `cp` build unchanged on both hosts.
    Done 2026-12-19: `compat/`; `cat` needs one patch.
14. **Patch set:** a directory of small, recorded patches against
    FreeBSD files, each with the reason nothing else worked, and a
    script that applies and checks them.
    Done when: the patch set applies cleanly to the pinned release.
    Done 2026-12-19: `patches/`, applied by `build.sh` into the
    object directory and checked by `build.sh check-patches`; three
    patches, two since Phase 5.

## Phase 4: first milestone

15. **Build the coreutils group** on both hosts.
    Done 2026-12-19: 75 of 76 on Fedora (not stty), 76 of 76 on
    macOS.
16. **Run FreeBSD's tests** for those programs on each host; record
    failures by cause (test assumes FreeBSD, real behaviour
    difference, compatibility bug). Some programs of the group have
    no tests (df, stty, id, nl, paste, who, uname, cksum and others;
    see `notes/decisions.md`); decide how those are checked against
    FreeBSD's behaviour, for example by comparing their output with a
    FreeBSD system's.
    Done 2026-12-19: `notes/coreutils-review.md`. No known
    compatibility bug is left; the remaining failures come from the
    test environment (FreeBSD programs the tests call, the host's
    `/bin/sh`, locale data) or from the kernel. Programs without
    tests get project tests with outputs recorded on FreeBSD.
17. **Review the result:** size of the patch set and of the
    compatibility library, and the list of failures. If the patch set
    is large, revise the approach before adding more programs.
    Done when: the review is written down and the decision to
    continue is recorded.
    Done 2026-12-19: `notes/coreutils-review.md`; continue
    ("Phase 5 decisions" in `notes/decisions.md`).

## Phase 5: first release

18. **Release tarball:** the layout of a source release (the FreeBSD
    sources it needs, build infrastructure, compatibility library,
    patches), a script that produces it, and a test that builds from
    the tarball alone. Include a notices file, installed with the
    programs, with the license texts and acknowledgements the
    imported code requires (see "Licenses with an advertising clause
    are accepted" in `notes/decisions.md`), and the GPL's text while a
    release contains GPL code.
    Done 2026-12-19: `scripts/mkrelease.sh` makes
    `mkfreebase-coreutils-15.2.tar.xz` from HEAD and the manifest
    `release/coreutils.files` (`build.sh manifest`, run on both
    hosts), reproducibly with GNU tar; `build.sh notices` writes
    `NOTICES` from the sources compiled in, and `build.sh install`
    installs it. A build from the tarball alone, with its tests,
    passes on both hosts (`notes/build-design.md`, "Releases").
19. **Man pages:** install FreeBSD's mdoc pages in FreeBSD's layout;
    check that the host's `man` reads them on both targets.
    Done 2026-12-19: the pages are installed gzip-compressed below
    `usr/share/man`; Fedora's man (man-db, groff) and macOS's
    (mandoc) show them through `MANPATH`.
20. **Signing and checksums:** SHA512 sums and a GnuPG signature.
    Done 2026-12-19: `scripts/mkrelease.sh` writes
    `CHECKSUM.SHA512-<name>`; `scripts/sign-release.sh` makes the
    detached signatures, with the release signing key
    (`release/signing-key.asc`).
21. **Publish** the first coreutils release.
    Done 2026-12-19: release `coreutils-15.2` on the repository's
    GitHub Releases.

## Phase 6: more groups

Before or with the first new group: project tests for the coreutils
programs that have no FreeBSD tests (step 16), which need a FreeBSD
15.2 system to record the expected outputs. Done 2026-12-20
(`tests/README`).

22. Add groups one at a time, each with its tests: a findutils
    equivalent (`find`, `xargs`), text tools (`grep`, `sed`, `sort`,
    `diff`, `diff3` as FreeBSD's release builds it, and awk if
    step 4 includes it), archivers
    (`gzip`, `pax`), and the rest of `usr.bin/` and `usr.sbin/` that
    makes sense off FreeBSD.
    Progress: findutils done 2026-12-20 (`notes/findutils-review.md`).
    The second coreutils release, `coreutils-15.2_1`, was made the
    same day with the fixes found on the way. The same day: textutils,
    archivers, miscutils, devtools, editors, nettools, sysutils and
    commutils, and revision 2 of every group. What each group leaves
    out, and why, is in its group file and in `notes/decisions.md`.
    Revision 3 (2026-12-20) added cron, at, daemon, newsyslog, inetd,
    fingerd, lpd and csh.
    Added for revision 4 (2026-12-21), so that mkfreebase alone
    gives a productive system: telnet and
    bsddialog; the imports with their own releases that provide
    FreeBSD commands (libarchive's tar, cpio, unzip and bsdcat; the
    ncurses programs clear, reset, tset, tput, tic, infocmp, toe and
    tabs; ldns's host and drill; the zstd command; dma with
    mailwrapper; OpenSSH, in the new ssh group); the UFS tools with
    dump and restore; the process tools (ps, pgrep and pkill, killall,
    top, w and uptime, limits, in the new procutils group); the
    account tools (su, login, passwd). Moved to Phase 10, with the
    reasons in `notes/decisions.md` ("Choices for
    a userland that stands alone"): the locale tools, the
    network-state tools (netstat, sockstat) and pwait. dpv is not in
    FreeBSD's release build.
    Done 2026-12-21.

## Phase 7: ports

A later nice-to-have. Not before the build infrastructure and the
base groups are done.

23. **Extend FreeBSD's ports to other systems,** the way pkgsrc
    works: what the ports framework assumes about FreeBSD, and what
    it would take to build ports with mkfreebase's userland on
    another host.
    Done when: the owner has decided whether and how to go on.

## Phase 8: maintenance

24. **Following FreeBSD:** a written procedure for moving the
    submodule to a patch level and to a new -RELEASE, with the
    patch-set size before and after as the measure of each move. With
    the first new release, in 2027, the GPL code left in the base of
    15.2 is cleaned up.
25. **Continuous integration** on the supported hosts, using free
    software services or self-hosted runners.
26. **Packaging:** help Homebrew, Termux, pkgsrc and distributions
    package the releases.
27. **Working with FreeBSD:** report the portability problems found
    in FreeBSD's sources and offer fixes, under FreeBSD's rules for
    contributions (step 5), when the owner decides to.

## Phase 9: more targets

Not before the two first targets work.

28. **Cross builds:** build the programs for another system or CPU
    with a cross compiler that is already installed.
    Done when: `cat`, `ls` and `cp` built on x86_64 Linux run on
    aarch64 Linux.
    Done (2026-12-21): every group built on x86_64 Fedora with clang
    for aarch64 against a sysroot of Fedora's, and run on aarch64
    Fedora (`notes/platforms.md`).
29. **More systems and CPU architectures,** one at a time: Linux with
    musl, FreeBSD itself as the control, Android (bionic; Termux as
    the first packager), the other BSDs.
    Linux is done (2026-12-21): Fedora on aarch64, Debian, Ubuntu's
    LTS release, AlmaLinux for Red Hat Enterprise Linux, and Alpine
    with musl (`notes/platforms.md`). The BSDs are done
    (2026-12-22): FreeBSD 15.2, NetBSD 11.1 and OpenBSD 8.0 on amd64
    and arm64 (`notes/platforms.md`, "BSD hosts"). The compatibility
    code for the BSD hosts was then audited, and the errors found
    are corrected (`notes/decisions.md`, "BSD host choices";
    `notes/facts.md`, "From the audit of the BSD host port").
    Android remains.
30. **Windows** through mingw-w64, after the others are stable.

## Phase 10: maybe

Recorded on 2026-12-20 with the goal of a userland that can be
dropped on a system with no other, as BusyBox can. Each is to be
decided later.

31. **FreeBSD's own copies of the libraries** the programs link from
    the host today (ncurses, zlib, OpenSSL, OpenPAM, libbz2,
    liblzma), so that mkfreebase needs only a kernel and a C
    library.
32. **A static build option,** as BusyBox has, for a system without
    shared libraries.
33. **The tools that operate the kernel:** init and getty, mount,
    umount and swapon, ifconfig, route and arp, ping and traceroute,
    dmesg and sysctl, kldload, losetup (mdconfig), fdisk (gpart),
    syslogd, the DHCP client, ipcs and ipcrm. FreeBSD's sources
    drive FreeBSD's kernel; a few could work elsewhere with
    compatibility work (ping and traceroute with raw sockets,
    syslogd on `/dev/log`, getty with termios), the rest would be
    rewrites, which the rule of one upstream does not allow.
34. **strings and ar,** which FreeBSD builds from its ELF toolchain;
    the toolchain is out of scope.
35. **What BusyBox has and FreeBSD's base does not:** dpkg and rpm,
    runit (runsv, sv, chpst), httpd, udhcpd, dnsd,
    start-stop-daemon, dos2unix, watch, setsid, ipcalc. They stay
    missing under the rule of one upstream.
36. **The locale tools** (locale, localedef, iconv, mkcsmapper,
    mkesdb), which need FreeBSD's own C library: they read and write
    its locale and converter files, and iconv uses its extensions.
    They come with item 31 only if FreeBSD's libc were part of it.
37. **The network-state tools** netstat and sockstat, which read
    FreeBSD's kernel network state; they need a compatibility layer
    that turns `/proc/net` (Linux) and macOS's structures into
    FreeBSD's.
38. **pwait,** which needs the exit status of a process that is not a
    child and kqueue's NOTE_REAP.
39. **Kerberos 5** (FreeBSD's Heimdal), for OpenSSH's GSSAPI
    authentication and the Kerberos programs.