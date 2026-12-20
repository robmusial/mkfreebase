# Roadmap

The steps from planning to the first release and after it, in order.
Each step ends with a condition that says when it is done.
`CONSIDERATIONS.md` records the decisions, the open questions and the
facts the steps confirm.

## Current state (2026-12-20)

- Done: Phases 0 to 5 (steps 1 to 21). Phase 6 has started.
- The coreutils group (76 programs and the shared library
  libstdbuf, 77 directories built and installed, with two static
  libraries) builds from the FreeBSD 15.2 sources on Fedora and
  macOS and installs below `$HOME/.local/mkfb`. It passes FreeBSD's
  tests except for 12 cases on Fedora and 8 on macOS, which come
  from the kernels, file systems and locale data, and all 156 of
  the project's cases recorded on FreeBSD
  (`notes/coreutils-review.md`).
- Releases, signed with the release signing key and published on
  the repository's GitHub Releases (the repository is still
  private, so only its collaborators can see them):
  - `coreutils-15.2` (2026-12-19);
  - `coreutils-15.2_1` (2026-12-20), which replaces it for users:
    it has the fixes of the check before Phase 6 and of the tests
    recorded on FreeBSD (copies between file systems and from
    `/proc`, crashes of `nl -b p` and `cut -b -n`, `who` with a
    file, `uname -p` on macOS and others; `notes/coreutils-review.md`,
    "Phase 6").
- The findutils group (find, xargs, locate with updatedb, lsvfs)
  builds and installs on both hosts and passes FreeBSD's tests
  except one case on each, and the project's 3 cases
  (`notes/findutils-review.md`). It is not released yet.
- A FreeBSD virtual machine on 15.2-RELEASE records FreeBSD's
  behaviour for the project's test cases (`tests/README`).
- No open questions (`CONSIDERATIONS.md`). On 2026-12-20 the owner
  left the open considerations to Claude's judgement; what was
  chosen is under "Phase 6 choices" there, for the owner to change.
- Next: the text tools group (grep, sed, sort's neighbours, diff,
  diff3, awk), step 22; and the owner's decision on a first
  findutils release.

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
   `scripts/survey-userland.sh`. Import decisions made by the owner
   on 2026-12-19.
5. **Follow FreeBSD's policy on LLM-assisted contributions.** The AI
   working group's final reports were expected in the fourth quarter
   of 2026. Read each status report and the committer's guide for
   it.
   Done when: the adopted policy is recorded in `CONSIDERATIONS.md`
   and the rules in `CLAUDE.md` follow it.
   Done 2026-12-19 by the owner's decision: FreeBSD has no adopted
   policy yet, the developer survey is enough for now, and nothing is
   sent to FreeBSD yet. Read the adopted policy before anything is
   offered to FreeBSD (step 30).

## Phase 1: decisions before code

6. **Design the build infrastructure** on FreeBSD's own `share/mk`:
   the entry point (in the role of NetBSD's `build.sh`); how the
   project's additions hook into `share/mk` without changing
   FreeBSD's files; native builds with the host's compiler, and cross
   builds with an installed cross compiler; where the compatibility
   library starts (`libegacy` and the cross-build headers); how
   paths compiled into the programs follow the install root.
   Done when: the design and its reasons are in `CONSIDERATIONS.md`.
   Done 2026-12-19: "Build design" in `CONSIDERATIONS.md`, with the
   details in `notes/build-design.md`. Cross builds are refused until
   step 23.
7. **Package groups:** which programs form the coreutils equivalent,
   then the other groups.
   Done when: the coreutils group's program list is fixed.
   Done 2026-12-19: `groups/coreutils`, 76 program directories and
   two libraries. `w` and `uptime` move to the group of ps and top.
   Since Phase 5 stdbuf and its library are in the group as well
   (the owner's decision).
8. **Install layout and versioning.** Decided: one install root, by
   default `$HOME/.local/mkfb`, with FreeBSD's layout inside;
   versions follow FreeBSD's -RELEASE and its patch levels, with a
   port-revision suffix (`15.2_1`) for the project's own revisions.
   See "Install layout and versioning" in `CONSIDERATIONS.md`.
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

10. **Test hosts:** the Fedora workstation (x86_64) and the MacBook
    (`robs-m5`, aarch64).
    Done when: each host has a C compiler and the checkout with its
    submodule.
    Done 2026-12-19: GCC on Fedora, Apple's clang on the Mac. The
    Mac's checkout is a git repository that the workstation pushes
    to over ssh (the GitHub repository is private), with the
    submodule from FreeBSD's public mirror.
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
    see `CONSIDERATIONS.md`); decide how those are checked against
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
    Done 2026-12-19: `notes/coreutils-review.md`; continue. The
    owner confirmed it the same day ("Phase 5 decisions" in
    `CONSIDERATIONS.md`).

## Phase 5: first release

18. **Release tarball:** the layout of a source release (the FreeBSD
    sources it needs, build infrastructure, compatibility library,
    patches), a script that produces it, and a test that builds from
    the tarball alone. Include a notices file, installed with the
    programs, with the license texts and acknowledgements the
    imported code requires (see "Licenses with an advertising clause
    are accepted" in `CONSIDERATIONS.md`), and the GPL's text while a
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
    (`release/signing-key.asc`; the owner's decision, in place of
    the hardware token).
21. **Publish** the first coreutils release.
    Done 2026-12-19: release `coreutils-15.2` on the repository's
    GitHub Releases (the owner's choice of place). The repository is
    still private, so only its collaborators see the release until
    the owner makes the repository public.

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
    same day with the fixes found on the way.

## Phase 7: more targets

Not before the two first targets work.

23. **Cross builds:** build the programs for another system or CPU
    with a cross compiler that is already installed.
    Done when: `cat`, `ls` and `cp` built on x86_64 Linux run on
    aarch64 Linux.
24. **More systems and CPU architectures,** one at a time: Linux with
    musl, FreeBSD itself as the control, Android (bionic; Termux as
    the first packager), the other BSDs.
25. **Windows** through mingw-w64, after the others are stable.

## Phase 8: maintenance

26. **Following FreeBSD:** a written procedure for moving the
    submodule to a patch level and to a new -RELEASE, with the
    patch-set size before and after as the measure of each move. With
    the first new release, in 2027, the GPL code left in the base of
    15.2 is cleaned up.
27. **Continuous integration** on the supported hosts, using free
    software services or self-hosted runners.
28. **Packaging:** help Homebrew, Termux, pkgsrc and distributions
    package the releases.
29. **mkcath:** replace uutils, nbsed and BWK awk there where
    mkfreebase's groups cover them (awk if step 4 includes FreeBSD's
    awk).
30. **Working with FreeBSD:** report the portability problems found
    in FreeBSD's sources and offer fixes, under FreeBSD's rules for
    contributions (step 5), when the owner decides to.

## Phase 9: ports

A later nice-to-have. Not before the build infrastructure and the
base groups are done.

31. **Extend FreeBSD's ports to other systems,** the way pkgsrc
    works: what the ports framework assumes about FreeBSD, and what
    it would take to build ports with mkfreebase's userland on
    another host.
    Done when: the owner has decided whether and how to go on.
