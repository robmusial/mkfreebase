# The coreutils group: tests and review

Roadmap steps 15 to 17, done 2026-12-19 on the Fedora workstation
(x86_64, glibc, btrfs and tmpfs) and the MacBook (aarch64, APFS).
The build and the test runner are described in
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
  FreeBSD.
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
project tests under `tests/` in the repository, whose expected
outputs are recorded on a FreeBSD 15.2-RELEASE system and checked
into the repository with the FreeBSD version they came from.

Done 2026-12-20, in Phase 6: 73 cases for those programs and for
copies between file systems with cp and cat, plain sh scripts rather
than ATF tests (`tests/README`), recorded on the FreeBSD virtual
machine (`notes/build-design.md`, "Tests"). Their first run showed
three bugs in the released programs, fixed on `main`:

- **nl -b p, -h p and -f p crashed on Linux** (segmentation
  fault): nl declares its regex error buffer as `char
  errorbuf[NL_TEXTMAX]` on the stack, and glibc's `NL_TEXTMAX` is
  `INT_MAX`. libmkfb's `limits.h` now gives all six `NL_` limits
  FreeBSD's values on every host.
- **who with a file argument failed on Linux** with "No error: 0":
  libmkfb's `setutxdb` took glibc's success value of `utmpxname`
  (0) for failure (Apple's returns 1). It now checks the value by
  host and, as FreeBSD's does, opens the file first, so a missing
  file gives "No such file or directory".
- **id's usage message lacked `id -A`**, since the programs were
  built `WITHOUT_AUDIT`. They are now built as FreeBSD builds them;
  on Linux the audit calls fail with ENOSYS, as on a FreeBSD kernel
  without `options AUDIT`, and macOS has them.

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

Decision: the approach holds; continue with Phase 5 (2026-12-19).
Before or alongside more groups:

1. Build the FreeBSD programs the tests call (`sh`, `jot`, `find`,
   `grep`, `sed`, `bc`, `mtree`, `chflags`, `stdbuf`, `nc`) and run
   the tests with FreeBSD's sh as `/bin/sh` of the tests
   (`ATF_SHELL`) and those programs first in `PATH`. That turns most
   remaining failures into a check of the programs.
2. A kqueue emulation for file events on Linux (tail -f).
3. stty on Linux.

## Phase 5: the release (steps 18 to 21)

Done 2026-12-19 on both hosts, after the decisions on the questions
of step 17 (`notes/decisions.md`, "Phase 5 decisions").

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
(below). "Built" counts the directories `build.sh build` builds and
installs: the 76 programs and libstdbuf. The group's two static
libraries, libsbuf and libxo, go to the stage before them and are
not counted.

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

stdbuf is in the group. Its library,
`libstdbuf`, is built shared and installed at
`usr/lib/libstdbuf.so.1` below the install root; stdbuf's own source
is unchanged. `stdbuf -o0` unbuffers a host program's output on both
hosts, except, on macOS, Apple's own programs in `/bin` and
`/usr/bin`, for which System Integrity Protection removes
`DYLD_INSERT_LIBRARIES`. The group now builds and installs 77
directories (75 programs before, stdbuf and libstdbuf).

### Measures at the end of Phase 5

The table of step 17, measured again on 2026-12-19:

| Measure | Size |
|---|---|
| Patches to FreeBSD files | 2 patches, 5 changed lines |
| Compatibility library | 43 C files and 68 headers, about 9,900 lines with license headers, about 7,100 without |
| FreeBSD sources compiled into libmkfb unchanged | 17 files (the regex library, fts, pwcache, login_cap, qsort, mktemp and others) |
| Build infrastructure | `build.sh`, `mk/`, the feature tests and the runner: about 1,600 lines without license headers |
| Release scripts | manifest, notices, tarball and signing: about 500 lines |

The patch set shrank while the group grew by stty and stdbuf; the
library grew by about half, mostly for the Phase 5 decisions (kqueue,
`statx`, error messages, ACL stubs, the `O_PATH` calls).

## Check before Phase 6

A review of the code and the documents on 2026-12-19, after the
release was published. The fixes are on
`main`; the published `coreutils-15.2` tarball does not have them.

### Defects found and fixed

- **`build.sh` hid failures in its exit status.** The status was
  that of the last operation, so `build.sh build install` exited
  with 0 when a program had not built, and `build.sh test` with 0
  whatever the tests did, because `scripts/tests.sh` always exited
  with 0. Now `build.sh` exits with 1 when any operation failed, and
  the runner with 1 when a case failed or was broken, as Kyua does.
  With the known failures below, `build.sh test` now exits with 1 on
  both hosts.
- **A signal did not stop the test run.** The runner's trap for
  `SIGINT` and `SIGTERM` removed the work directory and returned, so
  the shell went on with the next case. The traps now exit. The
  same trap was in `scripts/notices.sh`, `scripts/release-files.sh`
  and `compat/configure.sh`.
- **Temporary files had predictable names** (`/tmp/mkfb-*.$$`) in
  those four scripts, which another user of the machine could have
  put a symbolic link in place of. They now use `mktemp -d`.
- **A failure of a static library was silent.** When a library of a
  group did not build, `build.sh` exited with its message in the
  log only. The message now reaches the terminal.
- **`openat` with `O_DIRECTORY` read a mode that was not passed**
  (`compat/beneath.c`, Linux). `O_TMPFILE` includes `O_DIRECTORY`'s
  bit, and the wrapper tested for any bit of it, so every
  `O_DIRECTORY` open read a variable argument that the caller had
  not given. With `O_RESOLVE_BENEATH` that value went to
  `openat2(2)`, which fails with `EINVAL` on a mode without
  `O_CREAT`. No program of the group opens a directory with
  `O_RESOLVE_BENEATH` and three arguments, so no test showed it; a
  small test program did. The wrapper now tests as the GNU C library
  does.
- **The kqueue emulation could spin** (`compat/kqueue.c`, Linux).
  epoll reports an error or a hangup whatever was asked for, and a
  write filter did not take it as ready, so `kevent` would have
  called `epoll_wait` in a loop without sleeping. Both filters now
  return the event with `EV_EOF`, as kqueue does. A long timeout
  could also overflow the millisecond count, and a queue closed with
  `close(2)` left its inotify descriptor open; both are fixed. tail,
  the one user so far, registers no write filter.
- **`perror` flushed standard output** (`compat/strerror.c`).
  FreeBSD's `perror(3)` does not, so with standard output buffered
  the order of the two streams could differ from FreeBSD's.
- **stdbuf on macOS** wrote `DYLD_INSERT_LIBRARIES=:<library>` when
  the variable was set and empty.
- **White space in a path** (the checkout, `-M`, `-p`, `-D`) broke
  the build in the middle; `build.sh` now refuses it at the start.
- `build.sh -h` did not list `notices`, `manifest` and `version`;
  `op_install` built an argument list it never used; the comment
  above `op_build` described another function.

### Looked at and left

- **`fchmodat`, `fchownat`, `utimensat` and `fstatat` with
  `AT_RESOLVE_BENEATH` on Linux** resolve the directory part beneath
  the descriptor and then act on the last component, so a symbolic
  link as the last component is followed out of the tree where
  FreeBSD refuses it. cp uses these calls on files it has just
  created.
- **`statx(2)` refused by a sandbox** with `EPERM` (old container
  runtimes) is not taken as "missing"; only `ENOSYS` falls back to
  `fstatat(2)`, as in the GNU C library.
- **`NOTE_LINK`** is reported for every attribute change of a file
  that still has links; inotify does not tell a link count change
  from a `chmod`.
- **Compiler warnings** in the compatibility library with `-Wall
  -Wextra`: comparisons of the signed `wint_t` with glibc's unsigned
  `WEOF`, which compare equal as intended, and nothing else of
  substance.
- **The license header in small data files:** `groups/coreutils`,
  `groups/testtools` and `release/REVISION` had a describing
  comment and no license header, where `CLAUDE.md` asks for the
  header in new files. The headers were added after the check.

### Documents

Corrected: the status lines in `README.md` and `CLAUDE.md`, which
still said that no release existed; the count of the group's
directories; stty's state in "Build design"; the manifest's sources
in `notes/build-design.md` and in `release-files.sh`; step 17's
confirmation, which was still marked as open. Four entries under
"From memory" in `notes/facts.md` that the build and the tests
have settled moved to a section of confirmed facts.
`notes/build-design.md` gained the exit status, "Making a release"
and "Test hosts". The MacBook's copy was a checkout of an old commit
with newer files copied over it; its git state now follows the
workstation's (`notes/build-design.md`, "Test hosts").

### Results after the fixes

Both hosts were rebuilt from the changed tree (a change to `compat/`
rebuilds everything but bmake) and the tests run again, on macOS with
a plain `PATH`:

| Host | Built | Cases | Passed | Failed | Skipped | Expected failures |
|---|---|---|---|---|---|---|
| Fedora | 77 of 77 | 1002 | 932 | 12 | 54 | 4 |
| macOS | 77 of 77 | 1002 | 942 | 8 | 48 | 4 |

The numbers and the failing cases are those of the release
("Remaining failures" above); `build.sh` now ends such a run with
exit status 1. A manifest made afresh on both hosts with the changed
`release-files.sh` has the same 223 entries as the committed one.
`SIGTERM` ends the runner with status 143 and removes its work
directory. The signed tag `coreutils-15.2` verifies against
`release/signing-key.asc` and points at the commit the tarball was
made from.

## Phase 6: the recorded tests and the release 15.2_1

2026-12-20, on both hosts and the FreeBSD virtual machine, before
the second release. A second check of the code and the documents
was part of it.

### The recorded cases

The first 73 cases ("Programs without tests" above) grew to 159: 156
for the coreutils group and 3 for findutils (`tests/README`). Every
program directory of the group now has cases; rmdir's are with
mkdir's and dirname's with basename's. The added cases aim at what
depends on the C library and the kernel: number and date formats,
error messages and exit statuses, character classes in a UTF-8
locale, file times and modes. All 159 pass on both hosts.

A case that differed was first read as a possible bug. Those that
came from the system and not from a program were rewritten so that
they hold everywhere, and the difference went into
`notes/build-design.md`, "Known differences": the order of the
environment, the list of signals, the size of a directory, the mode
of a symbolic link, file times within one clock tick, `uname -i`
and `-b`.

### Defects found and fixed

In the programs of the release:

- **cp, cat and install copied nothing from a file of size 0 that
  has data** (Linux's `/proc`): libmkfb's `copy_file_range` took the
  size for the end of the file. `cat /proc/cpuinfo > file` wrote an
  empty file.
- **`cut -b -n` crashed on Linux** in a UTF-8 locale ("free():
  invalid pointer") and printed nothing on macOS. FreeBSD's cut
  moves the pointer `getline(3)` allocated and gives the moved
  pointer back to `getline(3)` and `free(3)`; FreeBSD's allocator
  lets it pass. A bug in FreeBSD's source that shows only elsewhere:
  patched (`patches/usr.bin/cut/cut.c.patch`). Nothing was sent to
  FreeBSD.
- **`uname -p` failed on macOS:** the kernel has no
  `hw.machine_arch` by number. libmkfb answers with `hw.machine`,
  as it does on Linux.
- **The strtol(3) family on Linux** did not set errno to EINVAL for
  a string without a number, as FreeBSD's does and FreeBSD's
  programs test. Wrapped in libmkfb.
- **strsignal(3):** FreeBSD's descriptions on both hosts
  ("Suspended", "Cputime limit exceeded"; no number after the text
  on macOS). FreeBSD's sh prints them for a command a signal ended.

In the build and the release tools:

- **`build.sh -U` recorded the installing user** in the METALOG, not
  FreeBSD's owners: `INSTALL_AS_USER` was still on.
- **An install as root on Linux named the group `wheel`** in the
  directories whose Makefile includes `src.opts.mk` first (cat, find
  and others), which Linux does not have: the mapping to group 0 came
  too late. It is in `mk/src.conf` now. Tested as root of a user
  namespace (`unshare -r`).
- **Patches of library directories were never applied:** `build.sh`
  applied them for programs only. No such patch exists yet.
- **The manifest took the sources of every group in the object
  directory,** so a coreutils manifest made next to a findutils
  build listed locate. `release-files.sh` reads the dependency files
  of the group's directories only.
- **`NOTICES` still left out the patched files.** The fix of the
  day before mapped the object directory's path back to FreeBSD's,
  but the compiler runs in the object directory and names a patched
  copy without any path ("cat.c"). `notices.sh` now resolves such
  names in the directory's place in FreeBSD's tree, and drops what
  is no file there (objects, generated sources). Checked in the
  installed file: `cat.c`, `tee.c` and `cut.c` are listed.
- **A release held every patch and test case,** also those of other
  groups, whose patches cannot apply in it (`build.sh
  check-patches`). `mkrelease.sh` takes the group's.

In findutils (`notes/findutils-review.md`): xargs on macOS did not
see that a command could not be executed.

### Looked at and left

- **The order of the environment, `uname -i` and `-b`, the texts of
  stdbuf's library:** known differences, with the reasons in
  `notes/decisions.md`, "Phase 6 choices".
- **`tail`, `wc -c` and the other readers on `/proc` files:**
  correct; they read to the end of the file.
- **No case can be recorded for behaviour FreeBSD does not have,**
  such as `/proc`. Those fixes were tested by hand on Fedora.

### Measures

| Measure | Value |
|---|---|
| Patches | 4 for the group's programs and test tools (`cat.c`, `tee.c`, `cut.c`, `xargs.c`), 20 added or removed lines; 4 more for locate's paths in findutils |
| Compatibility library | 45 C files and 70 headers |
| Recorded cases | 159 in 76 directories, recorded on 15.2-RELEASE amd64 |

### Results

From git and from the tarball `mkfreebase-coreutils-15.2_1.tar.xz`
alone, on macOS with a plain `PATH`:

| Host | Built | FreeBSD's cases | Passed | Failed | Skipped | Expected failures | Recorded cases |
|---|---|---|---|---|---|---|---|
| Fedora | 77 of 77 | 1002 | 932 | 12 | 54 | 4 | 156 of 156 |
| macOS | 77 of 77 | 1002 | 942 | 8 | 48 | 4 | 156 of 156 |

The failing cases of FreeBSD's tests are those of the first release
("Remaining failures" above).

## Phase 6: csh (2026-12-20)

tcsh, FreeBSD's csh and its former default shell for root, is
included for compatibility. `bin/csh` builds tcsh 6.22.04 from
`contrib/tcsh` and installs it as csh and tcsh. Its build runs a
helper, gethost, that it compiles with the host's compiler
(`HOST_CC`) and no libraries; gethost uses FreeBSD's interfaces, so
`mk/hostcc.sh` links it with libmkfb, as the build's other tools
are. FreeBSD has no tests for csh; the project's case
(`tests/bin/csh`) checks options, variables, arithmetic, loops,
modifiers and errors, recorded on FreeBSD 15.2.

## Results on 2026-12-21

Built from the repository (`main`, the state prepared for revision
4) on both hosts, with every group installed below one root.

| Host | Cases | Passed | Failed | Skipped | Expected failures | Broken | Recorded cases passed |
|---|---|---|---|---|---|---|---|
| Fedora | 1513 | 1433 | 21 | 55 | 4 | 0 | 162 of 162 |
| macOS | 1513 | 1442 | 19 | 48 | 4 | 0 | 162 of 162 |

The release `coreutils-15.2_4` was tested from its tarball alone, in
an install root that held nothing else: 1432 cases passed on Fedora
and 1439 on macOS. Three cases pass only once other groups are
installed, because they call their programs: `ls_tests:F_flag` runs
daemon (sysutils), nc (nettools) and pkill (procutils), and sh's
`fork1` and `fork2` run ps (procutils). On Fedora the host's ps
serves for the two sh cases.

The release `coreutils-15.2_5` was tested from its tarball with the
other eleven groups installed from theirs below the same root, on
four hosts (`notes/platforms.md`): 1433 cases passed on Fedora on
x86_64, 1370 on Fedora on aarch64 (which had no `shasum`, so 63
more cases were skipped), 1442 on macOS and 1365 on Alpine.
