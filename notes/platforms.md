# Systems and CPU architectures (Phase 9)

Built and tested on 2026-12-22 from `main` at revision 6, after the
BSD hosts were added: `build.sh tools stage`, then `build` and
`install` for every group into one install root, then `tests` and
`test` for every group, as a user, in a fresh object directory. The
hosts are described in `notes/build-design.md` ("Test hosts").

## Results

"Recorded" is the project's test cases, whose expected output was
recorded on FreeBSD 15.2 (`tests/README`), testtools' included;
"FreeBSD's" is the cases of FreeBSD's own tests that passed, of all
that ran. Every directory of every group built on every host, except
restore on Alpine, which needs `GLOB_ALTDIRFUNC`
(`notes/decisions.md`, "Phase 9 choices"). The first table is the
two CPU architectures of Fedora and macOS; the second is the other
distributions, all on x86_64. The BSD hosts have a section of their
own below.

| Group | Fedora x86_64 | Fedora aarch64 | macOS aarch64 |
|---|---|---|---|
| Recorded cases | 268 of 268 | 268 of 268 | 270 of 270 |
| coreutils | 1433 of 1513 | 1370 of 1513 | 1442 of 1513 |
| findutils | 24 of 27 | 24 of 27 | 25 of 27 |
| textutils | 412 of 420 | 413 of 420 | 415 of 420 |
| archivers | 199 of 199 | 193 of 194 | 193 of 199 |
| miscutils | 214 of 226 | 214 of 226 | 214 of 226 |
| devtools | 18 of 87 | 18 of 87 | 19 of 87 |
| sysutils | 401 of 511 | 401 of 493 | 419 of 480 |
| commutils | 3 of 4 | 3 of 4 | 4 of 4 |
| procutils | 47 of 55 | 48 of 55 | 50 of 55 |
| testtools | 926 of 946 | 926 of 946 | 926 of 946 |

| Group | Debian 13 | Ubuntu 26.04 | AlmaLinux 10 | Alpine 3.25 |
|---|---|---|---|---|
| Recorded cases | 268 of 268 | 268 of 268 | 268 of 268 | 267 of 268 |
| coreutils | 1429 of 1513 | 1429 of 1513 | 1367 of 1513 | 1365 of 1513 |
| findutils | 23 of 27 | 23 of 27 | 24 of 27 | 24 of 27 |
| textutils | 411 of 420 | 411 of 420 | 413 of 420 | 414 of 420 |
| archivers | 197 of 199 | 197 of 199 | 191 of 194 | 197 of 199 |
| miscutils | 214 of 226 | 214 of 226 | 214 of 226 | 215 of 226 |
| devtools | 18 of 87 | 18 of 87 | 18 of 87 | 18 of 87 |
| sysutils | 421 of 511 | 421 of 511 | 400 of 493 | 420 of 511 |
| commutils | 3 of 4 | 3 of 4 | 3 of 4 | 3 of 4 |
| procutils | 47 of 55 | 46 of 55 | 42 of 55 | 14 of 55 |
| testtools | 924 of 946 | 924 of 946 | 924 of 946 | 922 of 946 |

nettools' 20 cases are skipped without root on every host, and
editors and ssh have no FreeBSD tests. The counts include skipped
cases: devtools skips 67 (bmake's own tests, as on FreeBSD), and
macOS skips 6 of archivers' cases. The aarch64 Fedora, AlmaLinux and
Alpine hosts had no `shasum` (perl's Digest::SHA), so coreutils
skips 63 more cases there; the first two also had no Test::More, so
the perl tests of pax and growfs report one broken case instead of 6
and 19. macOS builds more of miscutils and sysutils (the programs
that need PAM's headers), so it has two more recorded cases, and
builds nothing of ssh, for want of OpenSSL's headers.

The failures of FreeBSD's tests are the host differences recorded
in `notes/<group>-review.md`: FreeBSD's kernel, file systems and C
library (makefs mounts its images, directory link counts, process
timing, the locales a host has). Some come from the test host, not
from the programs:

- In the containers, renice's, lockf's and env's `equal` cases fail
  (the container's limits on priorities and its process table).
- On Alpine, pkill's and pgrep's tests start a symbolic link to
  `/bin/sleep`, which is BusyBox there and takes the link's name for
  an applet; most of procutils' failures are these. sh's fork and
  `yes` cases read the host's ps, which is BusyBox's, and trap1
  needs `/usr/bin/true`. cd2 fails because musl's getcwd(3) does not
  return a path longer than `PATH_MAX`.
- A test that needs a program of another group (zgrep's cases need
  gzip, for one) passes only once that group is installed, which is
  why every group is installed before the tests run.
- On macOS two cases that depend on timing failed in this round and
  pass in others: daemon's `newsyslog` case, which gives its child
  0.2 seconds to write (1 failure in 12 runs alone), and the second
  of limits' two CPU time cases (`notes/procutils-review.md`).

## Tarball tests of revision 6

The twelve tarballs `mkfreebase-<group>-15.2_6.tar.xz` were built
and tested alone on eight hosts (2026-12-22): each unpacked outside
the checkout and built and installed into one install root, then
the tests of each run, on macOS with a plain `PATH`. On OpenBSD,
whose tar does not read xz, they were unpacked with `xz -dc`. Every
directory built, and the recorded cases passed as in the tables of
the round (testtools is not a release, so its 8 cases are not
counted here). The cases of FreeBSD's tests that passed:

| Group | Fedora x86_64 | Fedora aarch64 | macOS aarch64 | Alpine 3.25 |
|---|---|---|---|---|
| Recorded cases | 260 of 260 | 260 of 260 | 262 of 262 | 259 of 260 |
| coreutils | 1433 of 1513 | 1370 of 1513 | 1442 of 1513 | 1365 of 1513 |
| findutils | 24 of 27 | 24 of 27 | 25 of 27 | 24 of 27 |
| textutils | 412 of 420 | 413 of 420 | 415 of 420 | 414 of 420 |
| archivers | 199 of 199 | 193 of 194 | 199 of 199 | 197 of 199 |
| miscutils | 214 of 226 | 214 of 226 | 214 of 226 | 215 of 226 |
| devtools | 18 of 87 | 18 of 87 | 19 of 87 | 18 of 87 |
| sysutils | 401 of 511 | 401 of 493 | 419 of 480 | 420 of 511 |
| commutils | 3 of 4 | 3 of 4 | 4 of 4 | 3 of 4 |
| procutils | 47 of 55 | 48 of 55 | 50 of 55 | 14 of 55 |

| Group | FreeBSD amd64 | NetBSD amd64 | OpenBSD amd64 | FreeBSD arm64 |
|---|---|---|---|---|
| Recorded cases | 262 of 262 | 260 of 262 | 258 of 260 | 261 of 262 |
| coreutils | 1393 of 1513 | 1365 of 1513 | 1367 of 1513 | 1393 of 1513 |
| findutils | 26 of 27 | 25 of 27 | 24 of 27 | 26 of 27 |
| textutils | 417 of 420 | 414 of 420 | 416 of 420 | 417 of 420 |
| archivers | 193 of 194 | 193 of 194 | 199 of 199 | 193 of 194 |
| miscutils | 224 of 226 | 215 of 226 | 214 of 226 | 224 of 226 |
| devtools | 20 of 87 | 19 of 87 | 19 of 87 | 20 of 87 |
| sysutils | 426 of 493 | 426 of 493 | 425 of 511 | 426 of 493 |
| commutils | 4 of 4 | 4 of 4 | 4 of 4 | 4 of 4 |
| procutils | 53 of 55 | 48 of 55 | 51 of 55 | 53 of 55 |

These are the results of the build from the repository, but for
cases that depend on timing or on the path of the build: on macOS,
pax's six cases, skipped in the checkout because its path is too
long for them, ran and passed; on OpenBSD, ls's `t_flag` case
passed this time. FreeBSD on arm64 stands for the three BSDs on
arm64, whose builds from the repository are in the next section.

## BSD hosts (2026-12-22)

Built and tested in the same way as above, in the same round, on
FreeBSD 15.2, NetBSD 11.1 and OpenBSD 8.0, each on amd64 and on
arm64, in virtual machines (`notes/build-design.md`, "Test hosts").
Every directory of every group built and installed on all six,
except on OpenBSD the programs that need PAM, which OpenBSD does not
have (`notes/decisions.md`, "BSD host choices"); OpenBSD therefore
has two recorded cases fewer.

| Group | FreeBSD amd64 | FreeBSD arm64 | NetBSD amd64 | NetBSD arm64 | OpenBSD amd64 | OpenBSD arm64 |
|---|---|---|---|---|---|---|
| Recorded cases | 270 of 270 | 269 of 270 | 268 of 270 | 267 of 270 | 266 of 268 | 266 of 268 |
| coreutils | 1393 of 1513 | 1393 of 1513 | 1365 of 1513 | 1366 of 1513 | 1366 of 1513 | 1367 of 1513 |
| findutils | 26 of 27 | 26 of 27 | 25 of 27 | 23 of 27 | 24 of 27 | 24 of 27 |
| textutils | 417 of 420 | 417 of 420 | 414 of 420 | 414 of 420 | 416 of 420 | 416 of 420 |
| archivers | 193 of 194 | 193 of 194 | 193 of 194 | 193 of 194 | 199 of 199 | 199 of 199 |
| miscutils | 224 of 226 | 224 of 226 | 215 of 226 | 215 of 226 | 214 of 226 | 214 of 226 |
| devtools | 20 of 87 | 20 of 87 | 19 of 87 | 19 of 87 | 19 of 87 | 19 of 87 |
| sysutils | 426 of 493 | 426 of 493 | 426 of 493 | 426 of 493 | 425 of 511 | 425 of 511 |
| commutils | 4 of 4 | 4 of 4 | 4 of 4 | 4 of 4 | 4 of 4 | 4 of 4 |
| procutils | 53 of 55 | 53 of 55 | 48 of 55 | 48 of 55 | 51 of 55 | 51 of 55 |
| testtools | 939 of 946 | 939 of 946 | 926 of 946 | 925 of 946 | 926 of 946 | 926 of 946 |

The recorded cases that fail are host differences:

- enigma's, on FreeBSD's and NetBSD's arm64, FreeBSD's own enigma
  included: its key schedule depends on signed integer overflow,
  and the case was recorded on amd64 (`notes/facts.md`, "Confirmed
  on 2026-12-22"). OpenBSD's compiler gives the amd64 result.
- `cat dir` on NetBSD, whose read(2) of a directory returns its
  entries.
- tcpdchk's on NetBSD and OpenBSD, whose base systems have ftpd,
  which FreeBSD 15 removed.
- zic's on OpenBSD, whose localtime(3) reads no zone file outside
  `/usr/share/zoneinfo`, so zdump(8) shows UTC.

Of FreeBSD's tests, makefs's (it mounts its images, and needs root)
and sh's five cases that expect the host's programs first in `PATH`
fail on FreeBSD too. The rest of the failures on NetBSD and OpenBSD
are host differences of the kinds seen on Linux:

- the tests' FreeBSD paths (`/usr/bin/xo`, `/COPYRIGHT`,
  `/libexec/ld-elf.so.1`, the host's `/bin/echo`);
- the locales the host has: OpenBSD has no collation and no ISO 8859
  locales, and NetBSD's UTF-8 locales put `\f` and `\v` among the
  blanks (awk's `space` case);
- sh running a script without `#!` with the host's `/bin/sh`, which
  on OpenBSD rejects the NUL byte of shellproc7;
- getcwd(3) limited to `PATH_MAX` (sh's cd2);
- cp's sparse-file cases: libmkfb's `SEEK_HOLE` reports a file
  without holes;
- file times that move with the clock tick on OpenBSD, where ls's
  `t_flag` case fails in some runs (`notes/facts.md`); it failed in
  this round on amd64;
- extended attributes, which the file system of the NetBSD arm64
  host lacks: find's `find_xattr` case is skipped there.

The cases that depend on the host's processes were examined in the
audit that followed (`notes/facts.md`, "From the audit of the BSD
host port"):

- renice's three cases on NetBSD, pgrep's and pkill's `-U` and `-u`
  cases on OpenBSD and lockf's `termchild` case on every host failed
  for errors of the compatibility library, which are corrected;
- pgrep's and pkill's `-x` cases on NetBSD, which names a process
  after the file a symbolic link leads to;
- xargs's `parallel1` case on NetBSD, which has no `/var/empty`;
- limits' cases that run the host's `/usr/bin/time`, and pgrep's
  `-S` case, which looks for FreeBSD's kernel processes;
- tail's `longfile_r_enomem` case on NetBSD, whose dynamic linker
  cannot start under the case's memory limit;
- tail's `broken_pipe` case on OpenBSD, as on Linux and macOS: the
  write to a closed pipe raises SIGPIPE
  (`notes/coreutils-review.md`).

## Per host

- **Fedora on aarch64** builds as on x86_64. glibc's `<signal.h>`
  there reaches `<sys/user.h>`, which FreeBSD's must not replace
  (`notes/facts.md`, "Confirmed on 2026-12-21").
- **Debian and Ubuntu** need the netbase package for
  `/etc/protocols` and `/etc/services`, and the locales package for
  the recorded cases that use `en_US.UTF-8`; a case whose locale is
  missing is skipped. Ubuntu's gcc defines `_FORTIFY_SOURCE=3`, which
  the build undoes, as FreeBSD builds without it.
- **AlmaLinux** stands for Red Hat Enterprise Linux 10. Its OpenSSL
  has no ENGINE support, which OpenSSH's build takes into account.
- **Alpine** uses musl and BusyBox. The compatibility library
  supplies what musl lacks and makes FreeBSD's C locale
  (`notes/decisions.md`, "Phase 9 choices"); FreeBSD's m4, lex, sh
  and awk are build tools. man(1)'s recorded case fails there:
  Alpine has no locale(1), and man warns that it cannot run it.

## Cross build

On x86_64 Fedora with clang and lld, for aarch64, against a sysroot
copied from Fedora's aarch64 container image (glibc, the C++
library, and the development packages of `notes/build-design.md`):

    CC="clang --target=aarch64-redhat-linux --sysroot=$SR -fuse-ld=lld" \
    CXX="clang++ --target=aarch64-redhat-linux --sysroot=$SR -fuse-ld=lld" \
    ./build.sh -m linux-arm64 -p $ROOT -D $DEST tools stage \
        build=<group> install=<group>

Every directory of every group built and installed (65 MB). The
programs ran on aarch64 Fedora: cat, cp, ls, sort, sed, sh, awk,
tar, ssh, ps and find. Tests are not run in a cross build.
