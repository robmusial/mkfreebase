# Systems and CPU architectures (Phase 9)

Built and tested on 2026-12-21 from the `phase-9` branch: every
group with `build.sh tools stage`, then `build`, `install`, `tests`
and `test` for each group, as a user, in a fresh object directory.
The hosts are described in `notes/build-design.md` ("Test hosts").

## Results

"Recorded" is the project's test cases, whose expected output was
recorded on FreeBSD 15.2 (`tests/README`); "FreeBSD's" is the cases
of FreeBSD's own tests that passed, of all that ran. Every directory
of every group built on every host, except restore on Alpine, which
needs `GLOB_ALTDIRFUNC` (`CONSIDERATIONS.md`, "Phase 9 choices").

| Group | Fedora x86_64 | Fedora aarch64 | Debian 13 | Ubuntu 26.04 | AlmaLinux 10 | Alpine 3.25 |
|---|---|---|---|---|---|---|
| Recorded cases | 260 of 260 | 260 of 260 | 260 of 260 | 260 of 260 | 260 of 260 | 259 of 260 |
| coreutils | 1432 of 1513 | 1369 of 1513 | 1422 of 1513 | 1426 of 1513 | 1366 of 1513 | 1348 of 1513 |
| findutils | 24 of 27 | 24 of 27 | 23 of 27 | 23 of 27 | 24 of 27 | 24 of 27 |
| textutils | 412 of 420 | 413 of 420 | 411 of 420 | 411 of 420 | 413 of 420 | 402 of 420 |
| archivers | 199 of 199 | 193 of 194 | 197 of 199 | 197 of 199 | 191 of 194 | 197 of 199 |
| miscutils | 213 of 226 | 213 of 226 | 207 of 226 | 213 of 226 | 213 of 226 | 208 of 226 |
| devtools | 18 of 87 | 18 of 87 | 18 of 87 | 18 of 87 | 18 of 87 | 18 of 87 |
| sysutils | 399 of 511 | 399 of 493 | 419 of 511 | 419 of 511 | 399 of 493 | 419 of 511 |
| commutils | 3 of 4 | 3 of 4 | 3 of 4 | 3 of 4 | 3 of 4 | 3 of 4 |
| procutils | 47 of 55 | 48 of 55 | 47 of 55 | 46 of 55 | 42 of 55 | 14 of 55 |

nettools' 20 cases are skipped without root on every host, and
editors and ssh have no FreeBSD tests. The counts include skipped
cases: devtools skips 67 (bmake's own tests, as on FreeBSD). The
aarch64 Fedora, AlmaLinux and Alpine hosts had no `shasum` (perl's
Digest::SHA), so coreutils skips 63 more cases there; the first two
also had no Test::More, so the perl tests of pax and growfs report
one broken case instead of 6 and 19.

The failures of FreeBSD's tests are the host differences recorded
in `notes/<group>-review.md`: FreeBSD's kernel, file systems and C
library (makefs mounts its images, directory link counts, process
timing, the locales a host has). Alpine has more failures in
procutils, coreutils and textutils; they have not been looked into
yet.

## Per host

- **Fedora on aarch64** builds as on x86_64. glibc's `<signal.h>`
  there reaches `<sys/user.h>`, which FreeBSD's must not replace
  (`CONSIDERATIONS.md`, "Confirmed on 2026-12-21").
- **Debian and Ubuntu** need the netbase package for
  `/etc/protocols` and `/etc/services`, and the locales package for
  the recorded cases that use `en_US.UTF-8`; a case whose locale is
  missing is skipped. Ubuntu's gcc defines `_FORTIFY_SOURCE=3`, which
  the build undoes, as FreeBSD builds without it.
- **AlmaLinux** stands for Red Hat Enterprise Linux 10. Its OpenSSL
  has no ENGINE support, which OpenSSH's build takes into account.
- **Alpine** uses musl and BusyBox. The compatibility library
  supplies what musl lacks and makes FreeBSD's C locale
  (`CONSIDERATIONS.md`, "Phase 9 choices"); FreeBSD's m4, lex, sh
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
