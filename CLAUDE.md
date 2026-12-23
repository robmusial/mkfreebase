# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working
with code in this repository.

## Purpose

mkfreebase makes the FreeBSD userland available on other operating
systems and CPU architectures the way GNU's tools are: versioned
source packages that build with the host's C compiler and install
without root, whatever the kernel or the system C library. It does
not replace FreeBSD.

Twelve groups (`groups/`) build on both first targets, and their
releases (`<group>-15.2_6` now) are published on the repository's
GitHub Releases.
`ROADMAP.md` has the steps, with the current state and the next step at
its top.
`notes/decisions.md` has the decisions, their reasons and the open
questions; `notes/facts.md` has the facts confirmed so far.

## Requirements

These are decisions, not preferences:

- The goal is a userland that is the same on every system:
  FreeBSD's. A program's options are whatever the FreeBSD program
  has. Being like GNU, or unlike it, is not a goal either way.
- FreeBSD is the only upstream. Follow FreeBSD's releases only: the
  newest -RELEASE, which is 15.2 now, with its patch levels (`-p1`
  and later), then the next release when it is out. Use the sources
  unmodified; portability work goes in the compatibility library and
  the build infrastructure. Patch a FreeBSD file only when nothing
  else works, and keep each patch small and recorded.
- Change as little as possible. The build uses FreeBSD's own
  `share/mk` and FreeBSD's own per-program Makefiles under bmake. Do
  not replace them with other make files or another build system.
- The build infrastructure follows the model of NetBSD's `build.sh`:
  one entry point that bootstraps bmake, builds the compatibility
  library and builds the programs, for the host or for another
  system or CPU. Native builds use the host's C compiler; cross
  builds use a cross compiler that is already installed.
- FreeBSD's own userland code is ported (`bin/`, `sbin/`,
  `usr.bin/`, `usr.sbin/`, `secure/`, and the parts of `lib/` they
  need). The aim is a userland that can be dropped on a system that
  has no other, as BusyBox can, and give a productive system: the
  commands one works with every day, not the ones that operate the
  host's kernel. From FreeBSD's imports in `contrib/` and `crypto/`,
  include a permissive import that provides a standard FreeBSD
  userland command, large or small (libarchive's tar, cpio and
  unzip, OpenSSH, ldns, the zstd command, dma, the ncurses
  programs, awk, bc and the like); list and decide each candidate
  one at a time (decided 2026-12-20; before then large imports with
  their own releases were left out).
- The toolchain is out of scope: LLVM, clang and the binutils
  replacements. They are tied to the system, and their upstreams
  already provide packages. mkfreebase never builds or ships a
  compiler.
- The first targets are Fedora Linux on x86_64 and macOS on aarch64
  (Apple Silicon), and no others until those two work.
- Match what FreeBSD's release has. Where the default build of
  15.2-RELEASE has GPL code (GNU diff3), build it as FreeBSD does;
  what FreeBSD's base does not have stays missing and is left to the
  host. Do not swap a program for another for license reasons. The
  aim remains a userland under permissive licenses; the GPL code is
  cleaned up when the project moves to the next release in 2027. The
  project's own code is BSD 2-clause.
- Installation works without root and with it. Everything goes below
  one install root, by default `$HOME/.local/mkfb`; any other
  directory, or the root of the system, can be chosen. Inside the
  install root the layout is FreeBSD's (`bin/`, `sbin/`, `usr/bin/`,
  `usr/share/man/`, `etc/` and so on), wherever possible. Man pages
  follow the same rule.
- Versions follow FreeBSD's -RELEASE numbers, patch level included,
  so that it is always clear which FreeBSD release a package is.
- Ports are a nice-to-have: extending FreeBSD's ports to work on
  other systems, the way pkgsrc does. They are Phase 7 of the
  roadmap, after the base groups and before maintenance (Phase 8)
  and more targets (Phase 9). Do not start on them before the build
  infrastructure and the base groups (coreutils and the rest) are
  done.
- Keep "FreeBSD" out of the project's name and of any logo
  (trademark).

When a goal or a rule is unclear, ask the owner. Do not infer one
from older text in the repository or from what another project does.

## LLM assistance and FreeBSD

The work has to stay acceptable to FreeBSD's developers, so that they
can use the project and contribute to it.

- FreeBSD had no adopted policy on LLM-assisted contributions on
  2026-12-19; a working group was drafting one. The owner closed
  roadmap step 5 on that date: the developer survey is enough while
  nothing is sent to FreeBSD. See "FreeBSD and LLM-assisted work" in
  `notes/decisions.md`, and read FreeBSD's adopted policy before
  anything is offered to FreeBSD.
- Every commit made with LLM assistance carries a `Co-Authored-By`
  trailer that names the model. Never remove or rewrite these
  trailers; they are the project's record of what was LLM-assisted.
- Do not send anything to FreeBSD (bug reports, reviews, pull
  requests, mailing lists) unless the owner asks for it.

## Conventions

- C follows FreeBSD's `style(9)` (`share/man/man9/style.9` in the
  FreeBSD tree), since the project's code sits next to FreeBSD's.
- Makefiles follow FreeBSD's `style.Makefile(5)`
  (`share/man/man5/style.Makefile.5`).
- Shell scripts are POSIX sh.
- Markdown and plain-text documents are wrapped at 72 columns.
- New files carry this header (in the comment syntax of the file),
  followed by the license text from `LICENSE`:

  ```
  Copyright (c) 2026 Rob Musial
  Author: Rob Musial <rob@musials.net>
  SPDX-License-Identifier: BSD-2-Clause
  ```

  Imported code keeps its own notices unchanged.

## Working in this repository

- `upstream/freebsd` is a git submodule with FreeBSD's source tree,
  pinned to a release tag (`upstream/README`). After cloning, run
  `git submodule update --init --depth 1`; without `--depth 1` git
  fetches FreeBSD's whole history, several gigabytes. Never edit or
  commit inside it.
- `reference/netbsd/<release>/src` holds NetBSD's sources, kept only
  as the model for the build entry point (`reference/README`). They
  are not tracked by git; `scripts/fetch-reference.sh` downloads and
  verifies them. Never edit them either.
- The repository uses SHA-1 object names, as FreeBSD's does, so that
  the submodule is possible.
- The work moves between machines and systems (a Fedora workstation
  and a MacBook), through git. Keep build output out of the source
  tree, in a separate object directory for each host
  (`MAKEOBJDIRPREFIX`), and keep it ignored by git.
- The MacBook has GNU tools ahead of Apple's in `PATH`. A script or
  Makefile that works there can still fail on a stock Mac, so also
  test with a plain `PATH` (`/usr/bin:/bin:/usr/sbin:/sbin` plus
  bmake).
- Neither source tree has file names that differ only by case, so a
  checkout on a case-insensitive file system is safe.
- `notes/build-design.md` describes the build, how the Mac's copy is
  kept in step with the workstation's and what the FreeBSD virtual
  machine is for ("Test hosts"), and how a release is made ("Making a
  release"). `tests/README` describes the project's test cases, whose
  expected results are recorded on FreeBSD. Fixes made after a release
  are on `main` only; a new release of the same FreeBSD version takes
  the next revision in `release/REVISION` and is the owner's decision.
- Project knowledge belongs in the repository: rules in this file,
  decisions in `notes/decisions.md`, confirmed facts in
  `notes/facts.md`, steps and their state in `ROADMAP.md`, longer
  study notes and data in `notes/`. Claude's memory directory stays
  on one machine; a fresh clone must be enough to continue the work.
  `CONSIDERATIONS.md` is the owner's local working file; git ignores
  it, and nothing tracked depends on it.

## Checking facts

Statements in `notes/facts.md` under "From memory; check before
relying on it" have not been verified. Before relying on one, read
the source and move the fact into the confirmed sections or correct
it:

- FreeBSD source: the submodule `upstream/freebsd`. The repository is
  `https://git.FreeBSD.org/src.git`, mirrored at
  `https://github.com/freebsd/freebsd-src`; releases are tags of the
  form `release/15.2.0`.
- FreeBSD's support for building on Linux and macOS:
  `tools/build/make.py`, `tools/build/` and
  `tools/build/cross-build/` in that tree.
- FreeBSD releases and their support dates:
  `https://www.freebsd.org/releases/`.
- FreeBSD status reports, for the LLM policy:
  `https://www.freebsd.org/status/`.
- FreeBSD ports: `https://git.FreeBSD.org/ports.git`, mirrored at
  `https://github.com/freebsd/freebsd-ports`. Not in this repository.
- NetBSD's build infrastructure, the model: `build.sh`, `tools/`,
  `tools/compat` and `share/mk` in `reference/netbsd/11.1/src`.
