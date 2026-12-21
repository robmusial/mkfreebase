# Classification of FreeBSD 15.2's userland

Notes for roadmap step 4, 2026-12-19. Sources: `upstream/freebsd` at
tag `release/15.2.0`.

## Files

- `notes/userland-classes.tsv`: the classification, kept by hand. One
  line per program directory: directory, class, note. 642
  directories: every program directory of `bin/`, `sbin/`,
  `usr.bin/` and `usr.sbin/` (625, without the `tests` directories),
  and the 17 under `cddl/` and `gnu/` that build a program.
- `notes/userland-15.2.tsv`: the facts for each directory, made by
  `scripts/survey-userland.sh <objdir> notes/userland-classes.tsv`
  on the Fedora workstation (x86_64, glibc, GCC 16.2.1). Columns:
  - `default`: built by FreeBSD's default build for amd64 (from the
    parent Makefile's `SUBDIR`);
  - `prog`, `progs`, `scripts`, `libadd`: as FreeBSD's `share/mk`
    evaluates them, without `BOOTSTRAPPING`;
  - `import`: `contrib/` or `crypto/` directories its Makefiles name;
  - `spdx_gpl_cddl`: GPL or CDDL SPDX tags in the directory's own
    sources (none; imported sources are covered under "Imports");
  - `kernel_headers`: FreeBSD kernel or FreeBSD-only headers the
    sources include, as a hint;
  - `build`, `cause`: the result of building the directory alone with
    FreeBSD's bootstrap environment (`notes/freebsd-cross-build.md`,
    section 4): `ok`, `script` (nothing to compile) or `fail` with the
    first cause found;
  - `class`, `note`: copied from the classes file.

Regenerate both at each FreeBSD release; the classes file is the one
to review by hand.

## Classes

- **portable**: a general command that is useful on another system,
  even if it needs work in the compatibility library.
- **kernel**: bound to FreeBSD's kernel or to root. Its job is
  administering FreeBSD's kernel, devices, file systems, network
  stack, jails, accounts or system services, or it reads kernel state
  through interfaces that have no portable equivalent (libkvm,
  process sysctls). Not a priority (the project aims at installs
  without root).
- **toolchain**: compiler, linker, binutils, ELF and CTF tools. Out of
  scope.
- **import**: a command whose sources are an import from `contrib/`.
  Each has a decision below. Imports that are
  bound to the kernel (pf, openbsm, blocklist, wpa, ntp and others)
  are classed kernel instead.

| class     | dirs | default build | builds alone on Linux |
|-----------|-----:|--------------:|-----------------------|
| portable  |  212 |           205 | 111 ok, 6 scripts     |
| import    |   40 |            35 | 11 ok, 2 scripts      |
| kernel    |  371 |           363 | 15 ok, 14 scripts     |
| toolchain |   19 |            13 | 3 ok, 1 script        |

Of the 205 portable directories in the default build, 115 build alone
on Linux today with FreeBSD's bootstrap environment and no change.
The causes of the portable failures are listed in
`notes/freebsd-cross-build.md`, section 5 (counted there before the
reclassification below).

The rule for the portable class (2026-12-19): include as much as
possible, without pulling in the toolchain or anything
already ruled out (the imports left out, the CDDL code).

The 17 programs below were first judged unclear. They were classed
portable on 2026-12-19; each needs a host implementation of the
kernel interfaces it uses.

- ordinary commands elsewhere that read FreeBSD's kernel or account
  state directly: `ps`, `pkill` and `pgrep`, `top`, `w`, `killall`,
  `vmstat`, `netstat`, `sockstat`, `limits`, `su`, `login`,
  `passwd`, `at`, `mail`. Their data layer (libkvm, process sysctls,
  `master.passwd`) needs a host implementation; `su`, `login` and
  `passwd` work only when installed by root;
- `bin/getfacl` and `bin/setfacl` (FreeBSD's ACL system calls and
  NFSv4 ACLs) and `bin/chflags` (BSD file flags).

Reclassified later, as the groups showed what libmkfb covers:
`usr.bin/lsvfs` (Phase 6, the findutils group), which lists the file
system types through libmkfb's `vfs.conflist` and which updatedb(8)
runs.

Classed portable from the start, although they need kernel-specific
code paths, each with a host equivalent: `nproc`
(`cpuset_getaffinity`), `timeout` (`procctl` reaper), `pwait`
(kqueue process events), `tail` (kqueue), `uuidgen` (`uuidgen(2)`),
`mv` (`sys/acl.h`), `stty` (termios constants).

## Imports

The rule on 2026-12-19 was to include a permissive import only if
it provides a standard FreeBSD userland command and is small enough
to build with the project's build infrastructure. On 2026-12-20 the
size limit was dropped (`CLAUDE.md`, "Requirements"), so that the
userland can stand alone; the tables show the decisions that hold
now. Sizes are lines of C, C++, yacc and lex in the `contrib/`
directory.

Decided:

| import | commands | size | license | decision |
|--------|----------|-----:|---------|----------|
| contrib/one-true-awk | awk | 8.5k | Lucent | include |
| contrib/bc | bc, dc | 34k | BSD-2-Clause | include |
| contrib/diff | diff3 (gnu/usr.bin/diff3) | | GPL-2.0 | include for 15.2 (2026-12-19) |
| contrib/libarchive | tar, cpio, bsdcat, unzip | 248k | BSD-2-Clause | include (2026-12-20) |

Decided on 2026-12-19, and changed where a later date is given:

| import | commands | size | license | decision |
|--------|----------|-----:|---------|----------------|
| contrib/bmake | make, bmake | 32k | BSD-3-Clause | include; the build tool itself |
| contrib/byacc | yacc | | public domain | include |
| contrib/flex | lex | 15k | BSD-style | include |
| contrib/less | less, lessecho | 37k | Less License (2-clause) | include |
| contrib/nvi | vi, ex, view | 51k | BSD-3-Clause | include; FreeBSD's vi |
| contrib/ee | ee | 9.4k | BSD-2-Clause | include |
| contrib/mandoc | mandoc (man needs it) | 50k | ISC | include |
| contrib/libxo | xo, xohtml, xolint, xopo | 15k | BSD-2-Clause | include; df, du, wc and others link it |
| contrib/file | file | 23k | BSD-2-Clause | include |
| contrib/tnftp | ftp | 12k | BSD-2-Clause | include |
| contrib/netcat | nc | 2k | BSD | include |
| contrib/bzip2 | bzip2, bzip2recover | 7.9k | bzip2 (BSD-like) | include |
| contrib/xz | xz, xzdec, lzmainfo | 52k | 0BSD | include; gzip links liblzma |
| contrib/unifdef | unifdef | 3.3k | BSD-2-Clause | include |
| contrib/vis, contrib/unvis | vis, unvis | <1k | BSD | include |
| contrib/ts | ts | 171 | BSD | include |
| contrib/bsddialog | bsddialog | 9.7k | BSD-2-Clause | include |
| contrib/telnet | telnet | 16k | BSD-3-Clause | include |
| contrib/tcsh | csh, tcsh | 60k | BSD-3-Clause | include (2026-12-20): FreeBSD's csh and former default shell for root |
| contrib/ldns | drill, host | 55k | BSD-3-Clause | include (2026-12-20) |
| contrib/ncurses | tic, tput, infocmp and others | 89k | MIT-style | include the programs (2026-12-20); the library is the host's |
| sys/contrib/zstd | zstd | | BSD-3-Clause or GPL-2.0 | include (2026-12-20), with FreeBSD's libzstd |
| crypto/openssh | ssh, scp, sftp, sshd and the rest | | BSD-style | include (2026-12-20), in the ssh group |
| contrib/dma | dma, with mailwrapper | | BSD-3-Clause | include (2026-12-20) |

Not commands of their own, but sources that FreeBSD's own programs
compile in, and so come with those programs: `contrib/libdiff`
(diff, ISC), `contrib/libdivsufsort` (bsdiff, MIT), `contrib/mtree`
and `contrib/mknod` (xinstall, makefs, nmtree), `contrib/tzcode`
(zic, zdump, public domain).

Not built by FreeBSD's default build, so not candidates:
`contrib/com_err` (compile_et), `contrib/dialog` (gnu/usr.bin/dialog,
`MK_DIALOG=no`), `contrib/openpam` (pamtest).

`contrib/kyua` (the test runner) is classed kernel here and decided
in roadmap step 9 (test strategy).

## FreeBSD libraries the candidates need

`LIBADD` of the portable programs and the recommended imports in the
default build, by number of programs:

- libutil 19, libcasper 6 with libcap_fileargs 5 and libcap_syslog 1,
  libxo 5, libmd 5, libsbuf 4, libnetbsd 3, libopenbsd 2, libipsec 3,
  libfetch 1, libcalendar 1, libdiff 1, libstats 1, libmp 1,
  libtelnet 1, libbsddialog 1: FreeBSD's own, to be built from `lib/`
  for each target;
- libtinfow 9 and libncursesw 3, libedit 5, libcrypto 4, liblzma 4,
  libz 3, libbz2 2, libm 9, libmagic 1, libzstd 1, libcrypt 1,
  libregex 1, libpam 1: also on the hosts. Decided on 2026-12-19:
  link the host's for now, and revisit a library if something does
  not work correctly with it. liblzma and libmagic
  also come with imports that are included (xz, file); which copy
  those commands link is settled in roadmap step 6.
