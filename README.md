# mkfreebase

mkfreebase makes the FreeBSD userland available on other operating
systems and CPU architectures, the way GNU's tools are available on
every system: as versioned source packages that build with the host's
C compiler and install without root, whatever the kernel or the
system C library.

# tldr

LLM use throughout (Opus 5.5 and Mythos 5.2) if that's not your thing
I understand, go ahead and ignore.

Tracks FreeBSD's latest -RELEASE strictly. Bug for bug compatibility
is the primary goal.

Uses FreeBSD's own share/mk and bmake instead of Meson, etc.

As close to the real thing as possible, 63 patch files with about 400 changed lines. The rest of the work is separated out in compat/

Uses FreeBSD's own test suite (see notes/platforms.md).

Targets amd64 {GNU,musl}/Linux, {Free,Net,Open}BSD and arm64 GNU/Linux and macOS

Default is non-root local install but can be installed system wide.

# Quick start

You can either use the releases, or if you just want to build it (requires a C/C++
compiler, patch, and ncurses headers see notes/build-design.md for a full list)...

```
git clone --depth 1 --recurse-submodules --shallow-submodules https://github.com/robmusial/mkfreebase
cd mkfreebase
./build.sh tools
for i in $(./build.sh list-groups); do ./build.sh build=$i install=$i; done
```

and then to put the builds in your path...

```
r=$HOME/.local/mkfb
PATH=$r/bin:$r/sbin:$r/usr/bin:$r/usr/sbin:$PATH
MANPATH=$r/usr/share/man:
export PATH MANPATH
```

## But seriously, why?

At first I just wanted something like plan9port or 9base so I could enjoy
a FreeBSD-like environment even on systems I don't own or admin. That
made _some_ existing projects not right for me. I also wanted portable
packages. Then I thought it'd be nice to have a common environment to
script against on any system and some systems I have access to aren't
copyleft friendly, and FreeBSD already did their GPLinBase project.

That brings me to why FreeBSD?

I like FreeBSD. I also try to respect authors' and project's wishes,
and NetBSD and OpenBSD are less keen on LLM contributions than FreeBSD
so if this was ever going to be useful to anyone other than me, I wanted
upstream to at the very least not hate it.

So LLMs? Yes obviously. Done as transparently and with as much human
involvement as possible.

Why LLM? This was something I've wanted for awhile and have seen
disussions about in various forums, groups, etc. and for the most part
it seemed like everyone thought this was pointless for the effort it
required. Since this is essentially for an audience of one but happy
to share, LLMs really make sense here. Plus, Mythos was able to check it
for bugs, that's gotta be worth something.

Also the LLM use was essentially a thought experiment come to life, more on that soon.

## Summary

It does not replace FreeBSD. It takes the userland code from FreeBSD
releases, unmodified where possible, builds it with FreeBSD's own
make files under bmake, and adds what that code needs to build
elsewhere: a build entry point and a compatibility library in the
role gnulib plays for GNU.

The aim is that every command behaves the same, with the same
options, on every system it is installed on. That behaviour is
FreeBSD's. A package's version is the FreeBSD release it comes from.

Status: early development. The programs are built and released in
groups; the current releases, all at revision `_6` of FreeBSD 15.2
(the suffix is mkfreebase's own revision), are:

| Group | Programs |
|---|---|
| `coreutils` | cat, ls, cp, date, sort, sh, csh (tcsh) and the rest (79 directories) |
| `findutils` | find, xargs, locate with updatedb, lsvfs |
| `textutils` | grep, sed, awk, diff, diff3, patch, m4, ed and the text filters |
| `archivers` | tar, cpio, unzip and bsdcat (libarchive), pax, gzip, bzip2, xz, zstd, compress |
| `miscutils` | the remaining general commands: bc, calendar, file, units, time, bsddialog, the games and others |
| `devtools` | lex, yacc, rpcgen, ctags, indent, dtc, make with `share/mk` |
| `editors` | vi, ee, less, man and mandoc, the ncurses programs (tput, tic, clear, reset and others) |
| `nettools` | fetch, ftp, telnet, tftp and tftpd, nc, host and drill, finger and fingerd, whois, tcp_wrappers, inetd, lpd and lpr |
| `sysutils` | the UFS tools (newfs, fsck_ffs, dump, restore and others), makefs, mkimg, mtree, zic and zdump, msdosfs tools, bsdiff, chroot, cron, at, daemon, newsyslog, su, login, passwd |
| `commutils` | mail, dma with mailwrapper (sendmail), write, wall, talk, last, tip and cu, chat |
| `ssh` | OpenSSH: ssh, scp, sftp, ssh-agent, ssh-add, ssh-keygen, ssh-keyscan, sshd |
| `procutils` | ps, pgrep and pkill, killall, top, w and uptime, limits |

Some programs need a library's headers on the host and are left out
without them, as FreeBSD's build options leave them out: OpenSSH, dma,
host and drill need OpenSSL's (absent on a stock macOS); lock, cron,
at, su, login and passwd need PAM's (pam-devel on Fedora; OpenBSD has
no PAM). On OpenBSD, the libiconv package is needed.

They build from FreeBSD 15.2 on the systems listed under "Scope"
and pass FreeBSD's own tests except for cases that depend on
FreeBSD's kernel or file systems, and the project's tests of
FreeBSD's behaviour, whose expected results are recorded on FreeBSD
(`tests/README`). Each group's `notes/<group>-review.md` has its
results; each group file in `groups/` names what it leaves out and
why. See `notes/decisions.md` for the decisions so far,
`notes/platforms.md` for the results on each system and `ROADMAP.md`
for the steps.

## Scope

- In scope: FreeBSD's own code in `bin/`, `sbin/`, `usr.bin/` and
  `usr.sbin/`, and the parts of `lib/` those programs need.
- The aim is a userland that can be dropped on a system with no
  other, as BusyBox can, and give a productive system: the commands
  one works with every day, not the ones that operate the host's
  kernel.
- Also in scope, decided one program at a time: permissive imports in
  FreeBSD's `contrib/` and `crypto/` directories that provide a
  standard FreeBSD command, large or small (awk and bc, libarchive's
  tar, OpenSSH, ldns, dma, the ncurses programs), so that they behave
  as they do on FreeBSD.
- Out of scope: the toolchain (LLVM, clang and the binutils
  replacements).
- Licenses: mkfreebase builds what the FreeBSD release builds.
  FreeBSD 15.2 still has some GPL code in its base (GNU diff3, for
  one), and so has mkfreebase for now. The aim is a userland under
  permissive licenses; that is sorted out with the next FreeBSD
  release.
- Later, as a nice-to-have: FreeBSD's ports, extended to work on
  other systems the way pkgsrc does.

The first targets were Fedora Linux on x86_64 and macOS on Apple
Silicon (aarch64). The groups are now also built and tested on
Fedora on aarch64, Debian 13, Ubuntu 26.04 LTS, AlmaLinux 10 (for Red
Hat Enterprise Linux 10) and Alpine Linux 3.25 with musl, on
FreeBSD 15.2, NetBSD 11.1 and OpenBSD 8.0 on amd64 and arm64, and
cross built from x86_64 Linux for aarch64 Linux.

Everything is installed below one directory, by default
`$HOME/.local/mkfb`, in FreeBSD's own layout (`bin`, `sbin`,
`usr/bin`, `usr/share/man`, `etc`). No root access is needed.

## Getting the sources

A release tarball (`mkfreebase-<group>-15.2_6.tar.xz`) holds the
FreeBSD sources its group needs, so nothing else has to be fetched.
Releases are on the repository's GitHub Releases page, each with a
`CHECKSUM.SHA512-*` file and detached GnuPG signatures (`.asc`) made
with the release signing key in `release/signing-key.asc`,
fingerprint `7774 71B0 0DFA FC82 DEE7  BA65 4F37 E16C E9DA D4D1`:

    gpg --import release/signing-key.asc
    gpg --verify mkfreebase-coreutils-15.2_6.tar.xz.asc \
        mkfreebase-coreutils-15.2_6.tar.xz
    sha512sum -c CHECKSUM.SHA512-mkfreebase-coreutils-15.2_6

(On macOS: `shasum -a 512 -c`; on NetBSD: `cksum -a sha512 -c`; on
OpenBSD: `sha512 -c`.) OpenBSD's tar does not read xz; with the xz
package, unpack with `xz -dc <tarball> | tar xf -`.

From git, FreeBSD's source tree is a git submodule, pinned to a
release tag. After cloning this repository:

    git submodule update --init --depth 1

## Building

A C and a C++ compiler, patch(1) and a POSIX shell are needed;
`notes/build-design.md` ("Building on Linux distributions") lists
the packages for each distribution. Where OpenSSL's headers
are installed, factor uses OpenSSL for large numbers, as on FreeBSD;
without them it is built as FreeBSD builds it without OpenSSL. Where
the host has no libedit with `filecomplete.h`, or no libbz2 headers,
FreeBSD's own copies are built for the programs that need them. Then:

    ./build.sh tools build install

builds a release tarball's group, or the coreutils group in a git
checkout, and installs it below `$HOME/.local/mkfb` (`-p` chooses
another directory). In a checkout, `build=<group>` and
`install=<group>` name another group; `./build.sh list-groups`
lists them. `./build.sh tests test` builds and runs FreeBSD's tests
for the group, with FreeBSD's sh, find, grep and the other programs
the tests call, built for the tests only, and then the project's own
cases. The tests of every group call FreeBSD's coreutils, and a few
call programs of another group (zgrep runs zcat of archivers, zdiff
the diff of textutils), so install the groups before running their
tests, coreutils first.

The editors group (vi, less, ee) and talk link the host's ncurses,
whose development headers they need (ncurses-devel on Fedora). The
compressors link the host's zlib, libbz2, liblzma and libzstd where
it has them, and FreeBSD's own copies, which `build.sh` builds,
where it does not.

To build for another CPU on the same system, name the target with
`-m` and a cross compiler with `CC` and `CXX`; the build's own tools
are built with the host's `cc` and `c++`. The target's C library and
the development packages listed above must be in a sysroot, for
example one copied from a container image of the target system. For
a sysroot of Fedora on aarch64:

    CC="clang --target=aarch64-redhat-linux --sysroot=$SYSROOT -fuse-ld=lld" \
    CXX="clang++ --target=aarch64-redhat-linux --sysroot=$SYSROOT -fuse-ld=lld" \
    ./build.sh -m linux-arm64 tools build install

The target triple is the one the sysroot's compiler uses
(`aarch64-linux-gnu` for Debian's). A cross build cannot run the
tests.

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
installed as `usr/share/doc/mkfreebase/<group>/NOTICES` below the
install root.

## License

mkfreebase's own code is under the BSD 2-clause license; see
`LICENSE`. Code from FreeBSD keeps its own licenses and copyright
notices.
