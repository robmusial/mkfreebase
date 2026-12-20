# mkfreebase

mkfreebase makes the FreeBSD userland available on other operating
systems and CPU architectures, the way GNU's tools are available on
every system: as versioned source packages that build with the host's
C compiler and install without root, whatever the kernel or the
system C library.

It does not replace FreeBSD. It takes the userland code from FreeBSD
releases, unmodified where possible, builds it with FreeBSD's own
make files under bmake, and adds what that code needs to build
elsewhere: a build entry point and a compatibility library in the
role gnulib plays for GNU.

The aim is that every command behaves the same, with the same
options, on every system it is installed on. That behaviour is
FreeBSD's. A package's version is the FreeBSD release it comes from.

Status: early development. The current release, `coreutils-15.2_1`,
has the coreutils group (cat, ls, cp, date, sort and the rest, 76
programs); the suffix `_1` is mkfreebase's own revision of FreeBSD
15.2. It builds from FreeBSD 15.2 on Fedora Linux and macOS and
passes FreeBSD's own tests except for a few cases that depend on
FreeBSD's kernel or file systems, and the project's tests of
FreeBSD's behaviour, whose expected results are recorded on FreeBSD
(`notes/coreutils-review.md`, `tests/README`). See
`CONSIDERATIONS.md` for the decisions so far and `ROADMAP.md` for the
steps.

## Scope

- In scope: FreeBSD's own code in `bin/`, `sbin/`, `usr.bin/` and
  `usr.sbin/`, and the parts of `lib/` those programs need.
- Also in scope, decided one program at a time: small permissive
  imports in FreeBSD's `contrib/` directory that provide a standard
  FreeBSD command, such as awk and bc, so that they behave as they do
  on FreeBSD.
- Out of scope: the toolchain (LLVM, clang and the binutils
  replacements) and large third-party projects that publish their own
  portable releases, such as OpenSSH and libarchive.
- Licenses: mkfreebase builds what the FreeBSD release builds.
  FreeBSD 15.2 still has some GPL code in its base (GNU diff3, for
  one), and so has mkfreebase for now. The aim is a userland under
  permissive licenses; that is sorted out with the next FreeBSD
  release.
- Later, as a nice-to-have: FreeBSD's ports, extended to work on
  other systems the way pkgsrc does.

The first targets are Fedora Linux on x86_64 and macOS on Apple
Silicon (aarch64). More systems and CPU architectures are added once
those two work.

Everything is installed below one directory, by default
`$HOME/.local/mkfb`, in FreeBSD's own layout (`bin`, `sbin`,
`usr/bin`, `usr/share/man`, `etc`). No root access is needed.

## Getting the sources

A release tarball (`mkfreebase-coreutils-15.2_1.tar.xz`) holds the
FreeBSD sources its group needs, so nothing else has to be fetched.
Releases are on the repository's GitHub Releases page, each with a
`CHECKSUM.SHA512-*` file and detached GnuPG signatures (`.asc`) made
with the release signing key in `release/signing-key.asc`,
fingerprint `7774 71B0 0DFA FC82 DEE7  BA65 4F37 E16C E9DA D4D1`:

    gpg --import release/signing-key.asc
    gpg --verify mkfreebase-coreutils-15.2_1.tar.xz.asc \
        mkfreebase-coreutils-15.2_1.tar.xz
    sha512sum -c CHECKSUM.SHA512-mkfreebase-coreutils-15.2_1

(On macOS: `shasum -a 512 -c`.)

From git, FreeBSD's source tree is a git submodule, pinned to a
release tag. After cloning this repository:

    git submodule update --init --depth 1

## Building

A C compiler and a POSIX shell are needed. Where OpenSSL's headers
are installed, factor uses OpenSSL for large numbers, as on FreeBSD;
without them it is built as FreeBSD builds it without OpenSSL. Where
the host has no libedit with `filecomplete.h`, or no libbz2 headers,
FreeBSD's own copies are built for the programs that need them. Then:

    ./build.sh tools build install

builds the coreutils group and installs it below `$HOME/.local/mkfb`
(`-p` chooses another directory). `./build.sh tests test` builds and
runs FreeBSD's tests for it, with FreeBSD's sh, find, grep and the
other programs the tests call, built for the tests only, and then
the project's own cases.
`./build.sh -h` lists the operations and options;
`notes/build-design.md` describes the build. `build.sh` exits with
status 1 when a program did not build or a test case failed.

To use the programs and their manual pages:

    r=$HOME/.local/mkfb
    PATH=$r/bin:$r/sbin:$r/usr/bin:$r/usr/sbin:$PATH
    MANPATH=$r/usr/share/man:
    export PATH MANPATH

The empty entry at the end of `MANPATH` keeps the host's own manual
pages after FreeBSD's.

The license notices of the code compiled into the programs are
installed as `usr/share/doc/mkfreebase/coreutils/NOTICES` below the
install root.

## License

mkfreebase's own code is under the BSD 2-clause license; see
`LICENSE`. Code from FreeBSD keeps its own licenses and copyright
notices.
