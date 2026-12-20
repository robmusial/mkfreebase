# The coreutils group: tests and review

Roadmap steps 15 to 17, done 2026-12-19 on the Fedora workstation
(x86_64, glibc, btrfs and tmpfs) and the MacBook (`robs-m5`,
aarch64, APFS). The build and the test runner are described in
`notes/build-design.md`.

## Step 15: the build

The group has 76 program directories and two libraries
(`groups/coreutils`).

| Host | Built | Failed |
|---|---|---|
| Fedora | 75 | stty |
| macOS | 76 | none |

macOS also builds with a plain `PATH`
(`/usr/bin:/bin:/usr/sbin:/sbin` and the bootstrapped bmake).
stty does not build on Linux: FreeBSD's separate CTS and RTS flow
control bits (`CCTS_OFLOW`, `CRTS_IFLOW`) both map to Linux's one
`CRTSCTS`, which gives duplicate `case` labels in `print.c`, and the
line disciplines `SLIPDISC` and `PPPDISC` do not exist. A faithful
mapping is an open design question.

## Step 16: FreeBSD's tests

51 of the group's directories have tests; all of them build and
install below the test root on both hosts. `build.sh tests test`
runs them with `scripts/tests.sh`.

Results of the last run:

| Host | Cases | Passed | Failed | Broken | Skipped | Expected failures |
|---|---|---|---|---|---|---|
| Fedora | 1002 | 895 | 47 | 0 | 56 | 4 |
| macOS | 911 | 825 | 41 | 2 | 39 | 4 |

The cases are skipped because they require root or programs that are
not installed (FreeBSD's `require.progs`). After these runs, the
runner's cleanup fix and the xinstall fix below made `cp`'s `unrfile`
and install's `digest` (Fedora) and `stdin` (macOS) pass; the tables
show the runs before them.

### Compatibility bugs found by the tests, all fixed

The first run on Fedora had 71 failures and 5 broken programs. These
came from the compatibility library or the runner, and are fixed:

- **Wide-character stdio on the GNU C library.** glibc fixes a
  stream's orientation on first use and fails the functions of the
  other kind; FreeBSD's C library does not. `cat -v`, `cut`, `tr`,
  `fold`, `paste`, `expand`, `unexpand`, `fmt` and `sort` mix
  `getc` and `getwc` or `printf` and `putwchar` on one stream.
  libmkfb now implements the wide functions over the byte functions
  on glibc (`compat/wstdio.c`).
- **expr in FreeBSD 4 mode.** FreeBSD's cross-build `<unistd.h>`
  defines `check_utility_compat()` to return 1, which is right for
  the bootstrap tools and wrong for an installed expr (`expr --`
  failed). libmkfb has FreeBSD's own function.
- **cp -R into a new directory failed with EINVAL.** cp passes
  `st_mode`, file type included, as the creation mode; `openat2(2)`,
  which carries `O_RESOLVE_BENEATH` on Linux, rejects mode bits that
  `open(2)` and FreeBSD ignore. The mode is masked to 07777.
- **Sparse files.** Linux's `copy_file_range(2)` fills holes with
  zeros on tmpfs; FreeBSD's keeps them. libmkfb's `copy_file_range`
  skips holes with `SEEK_DATA` and `SEEK_HOLE` on both hosts.
- **dirname, basename, mkstemp.** glibc's `dirname("//")` is `//`,
  FreeBSD's `/`; glibc's `mkstemp(3)` needs six X's, FreeBSD's takes
  any number, which `mktemp -p dir name` uses. FreeBSD's sources are
  in libmkfb on Linux.
- **tail -f stopped with "kqueue: Function not implemented".**
  `kqueue()` now returns a descriptor and `kevent()` fails, so tail
  polls once a second, as FreeBSD's tail does on NFS.
- **install from a pipe left the file immutable on macOS.** A bug in
  FreeBSD's source: `install()` in `usr.bin/xinstall/xinstall.c`
  fills `from_sb` only for named files, and for `-` or `/dev/stdin`
  passes its uninitialized `st_flags` to `fchflags(2)`. On FreeBSD
  the stack holds zero there; on macOS the file got `uchg`. xinstall
  is built with `-ftrivial-auto-var-init=zero` (`mk/mkfb.post.mk`),
  which gives FreeBSD's behaviour without a patch. Not reported to
  FreeBSD (the owner's decision).
- **The runner:** paths made absolute; the shared file `regress.m4`
  of `usr.bin/tests` installed, which the TAP tests need; no
  `LC_ALL` (Kyua sets none, and `LC_ALL` overrode the tests' own
  `LC_CTYPE`); work directories removed even when a case left them
  unreadable or flagged.

### Remaining failures by cause

**The test assumes FreeBSD around the program** (the large majority):

- *FreeBSD programs outside the group*, which the tests call and
  which are then missing or the host's: `jot` (head, split, tail),
  `chflags` (chmod, ls, du), `daemon` (ls), `primes` (factor),
  `find -s` (ls), `bc -e` (dd), `mtree` (install), `stdbuf` (uniq),
  `nc -lU` (tee), `sed -i ''` (stat), `egrep` (du). These pass once
  those programs are installed.
- *The host's `/bin/sh`.* The tests run under `/bin/sh`, which is
  bash on both hosts (bash 3.2 on macOS), not FreeBSD's sh. Its
  builtins differ: `echo -e`, `echo -n` (dd, csplit, install),
  `printf` with `n$` (printf, wc), `test` (bin/test, macOS), `SHLVL`
  (printenv). bash 3.2 cannot define functions whose names start
  with a digit, so the date and ls test programs cannot even list
  their cases on macOS. echo's test calls `/bin/echo`, the host's.
- *Host locale data:* sort's Greek month names (`el_GR.UTF-8`), and
  wc's tests use `C.UTF-8`, which macOS lacks.
- *Host file system:* `du -A` on APFS counts sparse files
  differently.
- *How the run was started:* timeout's `exit_numbers` failed once on
  Fedora when the whole run was started as a background job, in which
  bash ignores `SIGINT` and `SIGQUIT` and atf-sh then prints those
  traps; it passes when the run is started in the foreground.

**Real behaviour differences from the host's kernel:**

- *Linux symbolic links have no mode:* `chmod -h` and `chmod -R -H`
  or `-P` on a link fail with "Operation not supported", where
  FreeBSD changes the link's mode.
- *tail -f on Linux* reacts within a second, not at once (polling
  without kqueue); the tests that wait 0.1 seconds fail. An
  emulation of kqueue's file events with inotify would fix it.
- *touch -t 196912312359.59* sets the time -1 on both hosts, which
  FreeBSD's VFS cannot (the test expects that failure).
- *tail's broken pipe test* expects tail to see `EPIPE` and print
  "tail: stdout"; on both hosts tail dies of `SIGPIPE`. Not yet
  explained.

**Messages of the host's C library:** `strerror(3)` is the host's,
so error messages differ in wording where the C libraries differ:
for `EILSEQ`, wc prints glibc's "Invalid or incomplete multibyte or
wide character" where FreeBSD prints "Illegal byte sequence"
(wc's `invalid` case, Fedora).

**Compatibility bugs left:** none known from the tests. stty on
Linux is a build failure, not a test failure.

### Programs without tests

df, stty, sync, id, nl, paste, who, true, false, uname, tty, nohup,
nice, mkfifo, fmt, expand, cksum, logname, pathchk and users have no
FreeBSD tests. Decision (2026-12-19, by recommendation): they get
project tests under `tests/` in the repository, written as ATF sh
tests like FreeBSD's, whose expected outputs are recorded on a
FreeBSD 15.2-RELEASE system and checked into the repository with
the FreeBSD version they came from. They run on every host with the
same runner. A FreeBSD system is needed to record them; FreeBSD
itself as a control target is roadmap step 24, and until then the
outputs can be recorded in a FreeBSD virtual machine. Until those
tests exist, the smoke tests of step 15 (below) are the check.

Smoke tests run by hand on both hosts after installing: sort, paste,
seq, expr, factor, tr, md5, sha256, cksum, cp -R, mv, rm, dd, tee,
stat, ls -lU, date, uname, id, df, du, timeout, nproc, kill -l,
env -i, who, test, printf.

## Step 17: review

| Measure | Size |
|---|---|
| Patches to FreeBSD files | 3 patches, 8 changed lines |
| Compatibility library | 32 C files and 54 headers, about 7,000 lines with license headers, about 4,800 without |
| FreeBSD sources compiled into libmkfb unchanged | 12 files (fts, pwcache, login_cap, mktemp and others) |
| Build infrastructure | `build.sh`, `mk/`, the feature tests and the runner: about 1,450 lines |

The patch set is small: three patches of one or two lines each, all
for members of FreeBSD's structures that other systems do not have
(`FILE`'s `_mbstate`, `sun_len`) or a type that differs (`wint_t`).
Every other difference is covered by the compatibility library, and
most of the library is declarations and thin wrappers. The test
failures that remain come from the environment, not from the build.

Decision: the approach holds; continue with Phase 5 (2026-12-19,
made under the owner's instruction to go on by recommendation; the
owner reviews it before Phase 5 starts).
Before or alongside more groups:

1. Build the FreeBSD programs the tests call (`sh`, `jot`, `find`,
   `grep`, `sed`, `bc`, `mtree`, `chflags`, `stdbuf`, `nc`) and run
   the tests with FreeBSD's sh as `/bin/sh` of the tests
   (`ATF_SHELL`) and those programs first in `PATH`. That turns most
   remaining failures into a check of the programs.
2. A kqueue emulation for file events on Linux (tail -f).
3. stty on Linux.

## Phase 5: the release (steps 18 to 21)

Done 2026-12-19 on both hosts, after the owner's decisions on the
questions of step 17 (`CONSIDERATIONS.md`, "Phase 5 decisions").

### Tests with FreeBSD's own tools

The programs the tests call (FreeBSD's sh, jot, find, grep, sed,
awk, bc, m4, cmp, xargs, primes, chflags and mtree, with libnetbsd,
libopenbsd and libregex) are the group `testtools`, installed below
the test root only. The tests run with FreeBSD's sh as `ATF_SHELL`
and as the shell of TAP and plain test scripts.

| Host | Built | Cases | Passed | Failed | Skipped | Expected failures |
|---|---|---|---|---|---|---|
| Fedora | 77 of 77 | 1002 | 932 | 12 | 54 | 4 |
| macOS | 77 of 77 | 1002 | 942 | 8 | 48 | 4 |

At the end of Phase 4 the numbers were 895 passed and 47 failed
(Fedora) and 825 passed and 41 failed of 911 cases (macOS). stty
now builds on Linux, and stdbuf and libstdbuf are in the group
(below), which has 77 directories.

The new tools found these compatibility bugs, all fixed:

- **Bracket expressions never matched on Linux.** glibc's `wint_t`
  is unsigned, FreeBSD's signed; FreeBSD's regex code compares
  against a negative "no character" value, so with glibc's type no
  bracket expression matched (`sort -k`, `expr`, `split -p`). C is
  compiled with FreeBSD's signed `wint_t` on Linux.
- **cp -Rp of a directory failed with EBADF on Linux.** cp opens the
  directories it creates with `O_SEARCH`, which is `O_PATH` on Linux,
  and Linux's `fchmod`, `fchown`, `futimens` and `fchflags` refuse
  such descriptors. libmkfb redoes them through `/proc/self/fd`.
- **dd's seek overflow check** passed because the cross-build
  header's `OFF_MAX` was unsigned.
- **tee to a socket:** Linux's `open(2)` of a socket fails with
  `ENXIO`, FreeBSD's with `EOPNOTSUPP`, on which tee connects to it.
- **Sparse files on tmpfs:** the runner works below `/var/tmp`, as
  tmpfs allocates holes read through a shared mapping.
- **A test that leaves processes** (uniq's `interactive`) hung the
  run for 300 seconds; the runner now ends what a case leaves
  running, as Kyua does.

### Remaining failures

The kernel and file system (`notes/build-design.md`, "Known
differences from FreeBSD"):

- chmod's `-h`, `-RH` and `-RP` (Linux symbolic links have no mode)
  and install's `metalog` (a link's mode is 0777 there);
- chmod `f` and ls `o` (no user-settable `uchg` on Linux, no `uarch`
  on either host);
- tail's `broken_pipe` (a write to a closed pipe raises `SIGPIPE`
  on both hosts where FreeBSD returns the bytes written);
- touch's `touch_absolute`, which is expected to fail on FreeBSD and
  passes here (the time -1 is accepted);
- du's `d` on btrfs and `A` and `t` on APFS (directory sizes and
  sparse files are counted differently).

The host's environment:

- sort's Greek month names come from the host's locale data;
- echo's `append_c_output` runs `/bin/echo`, the host's;
- ls's `F` needs FreeBSD's daemon(8), which is not built (it needs
  FreeBSD's `pidfile(3)` and process descriptors).

### The release

`scripts/mkrelease.sh coreutils` makes
`mkfreebase-coreutils-15.2.tar.xz` (6.4 MB; 8,028 files and 42 MB
unpacked) reproducibly from the committed tree (two runs give the
same SHA512), with `NOTICES` (the notices of every source compiled
in, and the Berkeley acknowledgement) and
`CHECKSUM.SHA512-mkfreebase-coreutils-15.2`. A build of
the tarball alone, with `build.sh -p <root> build install tests
test`, gives the results above on both hosts, on macOS with a plain
`PATH`.

The first builds from the tarball failed for missing files, which
the build from git had hidden. The manifest is now made from four
sources per directory: the dependency files of a complete build
(`release-files.sh` stops when a directory with sources has none,
and a change to `compat/`, `mk/` or `patches/` rebuilds everything
but bmake, so the staged libraries can no longer outlive their
objects); the directories of `.PATH`, since the dependency files name
a source found there without its directory; bmake's dependency graph
(`-dg1`), for a source a rule copies from elsewhere
(`sys/libkern/explicit_bzero.c` on macOS); and the commands of a dry
run against an empty object tree, with the tests, for files named
only in commands (gh-bc's manuals) or in `TESTSRC`
(`contrib/netbsd-tests`). The clean builds also showed that libmkfb's
renaming of `strerror`, `perror` and `strftime` broke C++ code that
names `std::strerror` (ATF on macOS); the renames apply to C only.

### The patch set

Two patches remain, `bin/cat/cat.c` and `usr.bin/tee/tee.c`. The
patch to `usr.bin/tr/str.c` is gone: with FreeBSD's signed `wint_t`
on Linux, FreeBSD's source compiles unchanged.

The release is signed with the release signing key
(`release/signing-key.asc`) and published on GitHub Releases as
`coreutils-15.2`.

### stdbuf

stdbuf is in the group (the owner's decision). Its library,
`libstdbuf`, is built shared and installed at
`usr/lib/libstdbuf.so.1` below the install root; stdbuf's own source
is unchanged. `stdbuf -o0` unbuffers a host program's output on both
hosts, except, on macOS, Apple's own programs in `/bin` and
`/usr/bin`, for which System Integrity Protection removes
`DYLD_INSERT_LIBRARIES`. The group now has 77 directories (75
programs before, stdbuf and libstdbuf).
