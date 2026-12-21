# Systems and CPU architectures (Phase 9)

Built and tested on 2026-12-21 from `main`: `build.sh tools stage`,
then `build` and `install` for every group into one install root,
then `tests` and `test` for every group, as a user, in a fresh
object directory. The hosts are described in
`notes/build-design.md` ("Test hosts").

## Results

"Recorded" is the project's test cases, whose expected output was
recorded on FreeBSD 15.2 (`tests/README`); "FreeBSD's" is the cases
of FreeBSD's own tests that passed, of all that ran. Every directory
of every group built on every host, except restore on Alpine, which
needs `GLOB_ALTDIRFUNC` (`notes/decisions.md`, "Phase 9 choices").
The first table is the two CPU architectures of Fedora and macOS;
the second is the other distributions, all on x86_64.

| Group | Fedora x86_64 | Fedora aarch64 | macOS aarch64 |
|---|---|---|---|
| Recorded cases | 260 of 260 | 260 of 260 | 262 of 262 |
| coreutils | 1433 of 1513 | 1370 of 1513 | 1442 of 1513 |
| findutils | 24 of 27 | 24 of 27 | 25 of 27 |
| textutils | 412 of 420 | 413 of 420 | 415 of 420 |
| archivers | 199 of 199 | 193 of 194 | 193 of 199 |
| miscutils | 213 of 226 | 213 of 226 | 213 of 226 |
| devtools | 18 of 87 | 18 of 87 | 19 of 87 |
| sysutils | 401 of 511 | 401 of 493 | 420 of 480 |
| commutils | 3 of 4 | 3 of 4 | 4 of 4 |
| procutils | 47 of 55 | 48 of 55 | 51 of 55 |

| Group | Debian 13 | Ubuntu 26.04 | AlmaLinux 10 | Alpine 3.25 |
|---|---|---|---|---|
| Recorded cases | 260 of 260 | 260 of 260 | 260 of 260 | 259 of 260 |
| coreutils | 1429 of 1513 | 1429 of 1513 | 1367 of 1513 | 1365 of 1513 |
| findutils | 23 of 27 | 23 of 27 | 24 of 27 | 24 of 27 |
| textutils | 411 of 420 | 411 of 420 | 413 of 420 | 414 of 420 |
| archivers | 197 of 199 | 197 of 199 | 191 of 194 | 197 of 199 |
| miscutils | 213 of 226 | 213 of 226 | 213 of 226 | 214 of 226 |
| devtools | 18 of 87 | 18 of 87 | 18 of 87 | 18 of 87 |
| sysutils | 421 of 511 | 421 of 511 | 400 of 493 | 420 of 511 |
| commutils | 3 of 4 | 3 of 4 | 3 of 4 | 3 of 4 |
| procutils | 47 of 55 | 46 of 55 | 42 of 55 | 14 of 55 |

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

## Tarball tests of revision 5

The twelve tarballs `mkfreebase-<group>-15.2_5.tar.xz` were built
and tested alone on four hosts (2026-12-21): each unpacked outside
the checkout and built and installed into one install root, then
the tests of each run, on macOS with a plain `PATH`. Every directory
built, and the recorded cases passed as in the tables above. The
cases of FreeBSD's tests that passed:

| Group | Fedora x86_64 | Fedora aarch64 | macOS aarch64 | Alpine 3.25 |
|---|---|---|---|---|
| coreutils | 1433 of 1513 | 1370 of 1513 | 1442 of 1513 | 1365 of 1513 |
| findutils | 24 of 27 | 24 of 27 | 25 of 27 | 24 of 27 |
| textutils | 412 of 420 | 413 of 420 | 415 of 420 | 414 of 420 |
| archivers | 199 of 199 | 193 of 194 | 199 of 199 | 197 of 199 |
| miscutils | 213 of 226 | 213 of 226 | 213 of 226 | 214 of 226 |
| devtools | 18 of 87 | 18 of 87 | 19 of 87 | 18 of 87 |
| sysutils | 401 of 511 | 401 of 493 | 420 of 480 | 420 of 511 |
| commutils | 3 of 4 | 3 of 4 | 4 of 4 | 3 of 4 |
| procutils | 47 of 55 | 48 of 55 | 50 of 55 | 14 of 55 |

These are the results of the build from the repository, but for two
differences on macOS: pax's six cases, skipped in the checkout
because its path is too long for them, ran and passed, and the
second of limits' two CPU time cases failed
(`notes/procutils-review.md`).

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
