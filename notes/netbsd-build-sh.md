# NetBSD's build.sh as the model for mkfreebase's entry point

Notes for roadmap step 3, 2026-12-19. Sources read:
`reference/netbsd/11.1/src` (NetBSD 11.1, `build.sh` revision
1.399.2.1) and, for comparison, `upstream/freebsd` (15.2.0). Paths
below are relative to those two trees; "NB" marks a NetBSD path and
"FB" a FreeBSD path where it is not obvious.

## 1. What build.sh does, step by step

### 1.1 Shell checks before anything else

1. Lines 51-60: `$1` may be `--shelltest` (test the shell and exit)
   or `--no-re-exec` (do not try another shell). Both are internal
   and undocumented.
2. Lines 69-201: feature tests, each run in a subshell with `eval`
   so that a syntax error does not kill the script: `!`, shell
   functions, `local` in functions (ksh93 fails, 92-104), `${var%x}`
   and `${var#x}`, IFS word splitting (zsh outside `emulate sh`
   fails, 126-136), `${1+"$@"}`, `$(...)`, and `getopts` or
   `getopt`. The test for `$(...)` with an unbalanced `)` is run but
   ignored (175-187), because too many shells fail it; the build
   avoids that construct instead.
3. Lines 218-276: if a test failed, try in order `$HOST_SH`,
   `/usr/xpg4/bin/sh`, `ksh`, `ksh88`, `mksh`, `pdksh`, `dash`,
   `bash`, each with `--shelltest`, and `exec` the first that passes
   with `--no-re-exec`. If `HOST_SH` was set and fails, it gives up
   at once (245). Otherwise it prints how to rerun and exits.

So the requirement on `/bin/sh` is: POSIX features plus `local`.
Rejected or known bad: Solaris `/bin/sh`, csh-syntax shells, ksh93,
zsh unless in sh emulation (comments at 228-232). The script's first
line is `#! /usr/bin/env sh` (line 1).

### 1.2 initdefaults (lines 482-647)

1. Checks that it runs from the top of the source tree: changes to
   `dirname $0` if `usr.bin/make` is not here, then requires
   `share/mk/bsd.own.mk` (492-497).
2. Cleans the environment: unsets `C_INCLUDE_PATH`,
   `CPLUS_INCLUDE_PATH`, `INFODIR`, `LESSCHARSET`, `MAKEFLAGS`,
   `TERMINFO`, sets `LC_ALL=C` (508-514). `setmakeenv` and
   `unsetmakeenv` (994-1030) record each variable in `$makeenv`, so
   that the same settings are later written into the make wrapper.
3. Host detection (526-533): `uname -s`, `-r`, `-m`, and `uname -p`
   with a fallback to `uname -m` when `-p` fails, prints `unknown`,
   or prints something that is not an identifier. `id -u` (533). The
   comment (516-517) says this must stay in step with `_HOST_OSNAME`,
   `_HOST_OSREL` and `_HOST_ARCH` in share/mk. In 11.1 those live in
   `share/mk/bsd.host.mk:46-58`, not `bsd.sys.mk` as the comment
   says.
4. Resolves symlinks in the current directory with `cd -P` and sets
   `TOP` from `pwd -P` (535-547).
5. `set_HOST_SH` (408-476): `HOST_SH` from the environment, else
   `/usr/xpg4/bin/sh` on SunOS, else the running shell's name from
   `ps -p $$ -o comm`, else `sh`; made absolute through `PATH`;
   must be executable and must pass `build.sh --shelltest`. Then
   `HOST_SH`, `BSHELL` and `CONFIG_SHELL` are exported to make
   (553-556).
6. `toolprefix=nb` (560). On Darwin, FreeBSD and Cygwin it adds `-X`
   to `MAKEFLAGS` against a small `ARG_MAX` (562-569).
7. Sets every `do_<operation>` to false (573-602), makes a scratch
   directory `${TMPDIR-/tmp}/nbbuild$$` removed by a trap on exit
   (609-611), exports `NETBSDSRCDIR=$TOP` (616), reads the NetBSD
   version with `sys/conf/osrelease.sh` (629), sets `BUILDSEED` and
   `MKARZERO=yes` (633-640).

### 1.3 Targets: MACHINE and MACHINE_ARCH (lines 649-954)

- `valid_MACHINE_ARCH` (664-772) is a table in the script: one line
  per `MACHINE`/`MACHINE_ARCH` pair, with optional `ALIAS=` names
  and `DEFAULT` or `NO_DEFAULT`.
- `getarch` (774-844) turns an alias or a bare `MACHINE` into a
  pair, or leaves `MACHINE_ARCH` empty when there is no default.
- `validatearch` (846-899) rejects unknown pairs with a specific
  message.
- `listarch` (901-954) backs the `list-arch` operation.
- In `parseoptions` (1576-1596): if `MACHINE` is unset it is taken
  from the host only when the host is NetBSD; on any other host
  `-m` is required ("MACHINE must be set, or -m must be used, for
  cross builds", 1582-1584). `-m` without `-a` resolves through the
  table; `-a` sets `MACHINE_ARCH` directly.

### 1.4 Options and operations: parseoptions (lines 1231-1613)

- Option string `a:B:C:c:D:Ehj:M:m:N:nO:oPR:rS:T:UuV:w:X:xZ:`
  (1233). Uses `getopts` if the shell has it, else old `getopt(1)`
  (1238-1257). Help text with every option and operation: 1104-1218.
- Options relevant to mkfreebase:
  - `-m MACH`, `-a ARCH`: target (1323-1328, 1265-1269).
  - `-c gcc|clang`: selects the compiler NetBSD builds; `clang` sets
    `HAVE_LLVM`, `MKLLVM`, `MKGCC=no` (1282-1295).
  - `-D DEST`: `DESTDIR` (1297-1301).
  - `-E`: expert mode, turns several fatal checks into warnings
    (1303-1305).
  - `-j NJOB` (1307-1310).
  - `-M MOBJ`: `MAKEOBJDIRPREFIX=MOBJ`, unsets `MAKEOBJDIR`, and
    records `TOP_objdir=MOBJ$TOP` (1312-1325).
  - `-O OOBJ`: unsets `MAKEOBJDIRPREFIX`, sets
    `MAKEOBJDIR=${.CURDIR:C,^$TOP,$OOBJ,}`, so the object tree
    mirrors the source tree under OOBJ without the `$TOP` prefix
    (1352-1363).
  - `-N 0..4`: `MAKEVERBOSE` (1330-1340). `-n`: `runcmd=echo`, a
    dry run of everything build.sh itself would do (1342-1344).
  - `-o`: `MKOBJDIRS=no` (1365-1367).
  - `-R`: `RELEASEDIR` (1374-1378). `-T`: `TOOLDIR` (1395-1400).
  - `-r`: remove `TOOLDIR` and `DESTDIR` first, and rebuild nbmake
    (1380-1383).
  - `-U`: `MKUNPRIVED=yes` (1402-1404). `-u`: `MKUPDATE=yes`, no
    `cleandir` first (1406-1408).
  - `-V VAR=VALUE` and `-Z VAR`: set or unset any make variable,
    with a check that the name is an identifier (1410-1423,
    1447-1451, 1000-1028).
  - `-w WRAPPER`: path of the make wrapper (1425-1429).
- Operations (1473-1572) are the remaining words: `build`,
  `distribution`, `release`, `tools`, `libs`, `obj`, `cleandir`,
  `makewrapper`, `install=DIR`, `kernel=CONF`, `sets`,
  `sourcesets`, `params`, `show-params`, `list-arch`, image targets
  and others. `name=arg` forms are split at `=` (1509-1533). Each
  sets `do_<name>=true` after `.` and `-` become `_` (1568-1571).
  At least one operation is required (1575).
- Then the make environment is fixed: `MAKEFLAGS` gets
  `-de -m $TOP/share/mk` and `MKOBJDIRS` (1603-1604); `TOOLDIR`,
  `MACHINE`, `MACHINE_ARCH`, `MAKEFLAGS` join `$makeenv` (1600);
  `USETOOLS=yes` unless set (1606-1610); `MAKEWRAPPERMACHINE` and
  `MAKE_OBJDIR_CHECK_WRITABLE=no` (1611-1612).

### 1.5 sanitycheck (lines 1618-1763)

- `install=` as non-root needs `-E` (1620-1630).
- `PATH` must hold only absolute directories, except a trailing `.`
  or empty entry (1632-1649).
- X11 and pkgsrc source directories are found or the run fails
  (1651-1698).
- macOS: if the active Xcode SDK is newer than the running macOS
  release, it looks for an older SDK under the Command Line Tools
  and Xcode, sets `SDKROOT` to the newest one not newer than the
  host, and fails without `-E` if there is none (1700-1762).

### 1.6 rebuildmake: bootstrapping nbmake (lines 1765-1980)

- `print_tooldir_make` (1858-1932) guesses where an existing
  `nbmake` is: `$TOOLDIR`, or `tooldir.<uname -s>-<uname -r>-<uname
  -p>` under the `-M`/`-O` object root, `$MAKEOBJDIRPREFIX$TOP`,
  `$TOP`, `$TOP/obj`, `$TOP/obj.$MACHINE` (1776-1856); failing
  that, any of `nbmake`, `bmake`, `make` in `PATH`, used only to
  ask share/mk for `TOOLDIR` via `nobomb_getmakevar` (956-969).
- If found, it is rebuilt only when a `usr.bin/make/*.[ch]` file is
  newer (`-nt`, 1939-1948). The comment at 1882-1932 explains the
  cycle: `TOOLDIR` depends on share/mk and on the object directory,
  which need a working make to compute.
- To build: in the scratch directory run
  `tools/make/configure` with `CC=${HOST_CC-cc}`, `HOST_CPPFLAGS`,
  `HOST_CFLAGS` (default `-O`) and `HOST_LDFLAGS` (1966-1973), then
  `buildmake.sh` (1974). `configure` is a generated autoconf script
  that is checked in, so the host needs only `sh` and a C compiler,
  not autoconf. `tools/make/configure.ac:30-50` checks for `sh`,
  `regex.h`, `poll.h`, a library with `regfree`, and a few
  functions. `tools/make/buildmake.sh.in:26-32` compiles every
  `usr.bin/make/*.c` with `-D_PATH_DEFSYSPATH=$NETBSDSRCDIR/share/mk`
  and links `nbmake`; no make program is needed for this.
- Object files left in `usr.bin/make` are removed (1978).

### 1.7 validatemakeparams (lines 1991-2217)

- `MAKECONF`: from the environment, else `$TOP/mk.conf` if it
  exists, else share/mk's default `/etc/mk.conf` (1993-2020).
- Reads `MKOBJDIRS`, `MKUNPRIVED`, `MKUPDATE` back from make, so
  `mk.conf` settings count (2026-2028).
- Non-root without `-U` or `-E` is fatal: "-U or -E must be set for
  build as an unprivileged user" (2030-2034).
- Asks make for `TOOLCHAIN_MISSING` and `EXTERNAL_TOOLCHAIN`, and
  fails if the target has no in-tree toolchain and no external one
  is named (2036-2060).
- Creates the top object directory itself with `mkdir -p` for `-M`
  and `-O` and `MAKEOBJDIRPREFIX` cases, else with `make obj
  NOSUBDIR=`, then `make obj` in `tools` (2062-2109).
- Reads `TOOLDIR`, `DESTDIR`, `RELEASEDIR` from make and fails if
  they differ from what was given on the command line or in the
  environment (2114-2140). Defaults: `TOOLDIR` is
  `${_SRC_TOP_OBJ_}/tooldir.${HOST_OSTYPE}`
  (`share/mk/bsd.own.mk:352-355`), `DESTDIR` is
  `${_SRC_TOP_OBJ_}/destdir.${MACHINE}` (2123), `RELEASEDIR` is
  `${_SRC_TOP_OBJ_}/releasedir` (2127).
- `TOOLDIR` must not be empty or `/` (2147-2150). `DESTDIR=/` is
  refused for cross builds, for `distribution` and `release`, and
  without `-E` (2153-2171).
- If `$DESTDIR/METALOG` exists, a later run without `-U` is fatal,
  so that one `DESTDIR` is not filled half privileged and half not
  (2179-2200).

### 1.8 createmakewrapper (lines 2219-2323)

- Removes `TOOLDIR` and `DESTDIR` for `-r` (2223-2231), creates
  `$TOOLDIR/bin` (2234), rebuilds nbmake if the final `TOOLDIR`
  differs from the guess (2245-2250), copies it to
  `$TOOLDIR/bin/nbmake` (2252-2259).
- Writes `$TOOLDIR/bin/nbmake-$MACHINE` (or `-w` path, with
  `-$BUILDID` if set; 2263-2268): a `#! $HOST_SH` script that sets
  or unsets every variable in `$makeenv`, sorted and quoted with
  `shell_quote` (311-347), then `exec`s
  `$TOOLDIR/bin/nbmake "$@"` (2283-2318). With `-n` it prints the
  script instead.
- The wrapper is usable by hand: after one `build.sh tools`, a
  developer runs `nbmake-amd64` in any subdirectory and gets the
  same environment as build.sh.

### 1.9 main and the operations (lines 2904-3093)

Order: `initdefaults`, `parseoptions`, `sanitycheck`, status lines
(2912-2932), `rebuildmake`, `validatemakeparams`,
`createmakewrapper`, `setup_mkrepro` (2939-2942), then each
operation in command-line order (2946-3082):

- `tools`: `buildtools` (2337-2350): `obj-tools`, `cleandir` in
  `tools` unless `-u`, then `make build_install` in `tools`.
- `build`, `distribution`, `release`: the wrapper runs the
  top-level target of the same name. `build` itself runs
  `check-tools`, `cleandir`, `obj`, `do-tools` (if `USETOOLS`),
  `includes`, `do-lib`, `do-build` and others in order
  (NB `Makefile:213-259`, 294-300).
- `install=DIR`: `make installworld INSTALLWORLDDIR=DIR`
  (2660-2666); refused for `/` on a cross build (3053-3062), and the
  Makefile refuses it too (NB `Makefile:333-350`).
- `setup_mkrepro` (2789-2902): with `-P`, `MKREPRO_TIMESTAMP` is the
  newest commit time of the source tree (CVS through `nbcvslatest`,
  or `git log -1 --format=%ct`).

### 1.10 The tools tree and the host-program framework

- `tools/Makefile` builds, in order, `host-mkdep`, `compat`
  (libnbcompat), `binstall`, then `date`, `mktemp`, `sed`, and a
  long list of NetBSD programs and the toolchain (`tools/Makefile:
  76-130`, toolchain bits 25-58, LLVM 132-147). Each tool lands in
  `$TOOLDIR/bin` with the prefix `nb`.
- `tools/<name>/Makefile` sets `HOSTPROGNAME` and `HOST_SRCDIR` and
  includes `tools/Makefile.host` (for example `tools/cat/Makefile`,
  `tools/sed/Makefile`).
- `tools/Makefile.host:10-15` includes
  `$TOOLDIR/share/compat/defs.mk`; lines 23-38 set `.CURDIR` to the
  program's own directory, include its real Makefile, and set
  `.CURDIR` back; lines 45-63 install into `HOST_BINDIR`. It ends
  with `bsd.hostprog.mk` (85).
- `share/mk/bsd.prog.mk:4` wraps the whole file in `.ifndef
  HOSTPROG` (ends at 690), so the real Makefile's
  `.include <bsd.prog.mk>` does nothing in that context.
- `share/mk/bsd.hostprog.mk` compiles `.lo` objects with
  `HOST_COMPILE.c` and links with `HOST_LINK.c` (106-130); it also
  rewrites the yacc and lex rules to put `nbtool_config.h` first
  (162-178).
- `share/mk/bsd.host.mk` defines `HOST_CC` (default `cc`),
  `HOST_CFLAGS` (`-O`), `HOST_CXX`, `HOST_CPP`, `HOST_LD`,
  `HOST_AR`, `HOST_RANLIB`, `HOST_LN`, `HOST_SH` (default
  `/bin/sh`), and `HOST_OSTYPE` (`<os>-<release>-<arch>`), and adds
  `-D_FILE_OFFSET_BITS=64` and the large-file macros on Linux
  (18-70).
- `tools/Makefile.nbincludes` copies a set of NetBSD kernel and
  libc headers into `$TOOLDIR/include/nbinclude` for tools that
  need NetBSD's on-disk formats (disklabel, ufs, cd9660).
- With `-U`, `bsd.own.mk:1607-1615` sets
  `INSTPRIV=-U -M ${METALOG} -D ${DESTDIR} -h sha256`; `install` is
  NetBSD's own `$TOOLDIR/bin/<gnu-platform>-install`
  (`bsd.own.mk:454`), which writes owner, group, mode and a SHA-256
  for every installed file into `$DESTDIR/METALOG` instead of
  calling `chown`. The sets are later made from METALOG, so the
  ownership is right in the archives without root.

Observation, read but not run (the text of line 52 and the README
remark were checked again on 2026-12-19):
`share/mk/bsd.host.mk:52` reads `${HOST_ARCH:...}` where the line
before set `_HOST_ARCH`. Unless `HOST_ARCH` is set elsewhere, the
`uname -p` result is always discarded and `uname -m` is used, while
build.sh uses `uname -p` (529-532). On macOS on Apple Silicon these
differ (`arm` and `arm64`), so build.sh's guess of `TOOLDIR` would
miss and it would fall back to asking make. `tools/compat/README`
also says "build.sh is not working yet on M1-based Macs".

## 2. Design parts: TAKE, ADAPT, LEAVE

### TAKE

- **One POSIX sh script at the top of the tree, run from anywhere.**
  It finds the tree from `$0` and checks that it is the right tree
  (NB 492-497). The project's rule is POSIX sh, so this fits.
- **Shell self-test and re-exec** (NB 36-279). Worth taking in a
  smaller form: test only the features the script uses. If the
  script avoids `local`, the list of accepted shells is wider; see
  question 1.
- **Environment cleanup and `LC_ALL=C`** (NB 508-514). The same
  host problems (`C_INCLUDE_PATH`, a stray `MAKEFLAGS`) apply. On
  Fedora, `tools/build/make.py:364-369` also unsets the bash
  `BASH_FUNC_which%%` and module functions; add those.
- **Host detection with uname, done once in the script and passed
  to make.** Keep it in one place and pass the result in, so that
  the script and the make files cannot disagree (the NetBSD
  observation at the end of section 1).
- **Bootstrapping make from source with only sh and cc**, skipped
  when an up-to-date copy is already there (NB 1934-1980). For
  mkfreebase the source is FreeBSD's `contrib/bmake` (version
  20251111), whose `boot-strap` script and generated `configure`
  need only sh and cc, as FreeBSD's `make.py` uses them
  (FB `tools/build/make.py:88-155`). The "up to date" test should
  compare the bmake version and configure arguments, as make.py
  does (FB 95-133), not file times with `-nt`.
- **Build bmake with the default system path pointing at FreeBSD's
  `share/mk`** in the tree, like NB `buildmake.sh.in:28`
  (`_PATH_DEFSYSPATH`) and FB `make.py:114-116`
  (`--with-default-sys-path`). Then plain `bmake` in any program
  directory finds the right `share/mk`.
- **The make wrapper script** `bmake-<target>` in the tool
  directory, with every setting recorded and quoted (NB 2219-2323).
  This is what lets a developer work in one program directory
  without the entry point, which suits the "change as little as
  possible" rule: the programs' own Makefiles are run as they are,
  only with the right environment.
- **Object directories outside the tree, one per host and target**,
  through `MAKEOBJDIRPREFIX` (`-M`), and the entry point creating
  the top object directory itself (NB 2062-2109). This matches the
  CLAUDE.md rule on per-host object directories.
- **Read back the final paths from make and fail on a mismatch**
  (NB 2114-2140), and refuse an empty or `/` tool directory
  (2147-2150).
- **`-n` dry run, `-j`, `-u` (no clean), `-r` (remove first), `-V`
  and `-Z`.** Cheap and useful. FreeBSD uses `-DWITHOUT_CLEAN` for
  `-u` (FB `make.py:345-357`).
- **Operations as words after the options, run in order**, with
  `name=arg` forms (NB 1473-1572). A small set fits mkfreebase:
  `tools` (bmake and the compatibility library), `build`,
  `install=DIR`, `makewrapper`, `show-params`, `list-targets`.
- **macOS SDK check** (NB 1700-1762). FreeBSD's libegacy already
  depends on finding the SDK (FB `tools/build/Makefile:41-55`); a
  mismatched SDK is a known failure, and a clear message is cheap.

### ADAPT

- **Target naming.** NetBSD's target is always NetBSD, so a target
  is a `MACHINE`/`MACHINE_ARCH` pair (NB 664-772). mkfreebase's
  target is a system and a CPU: for example Linux with glibc on
  x86_64, macOS on aarch64. The table idea fits; the columns
  change: target name, the host OS family it means, the FreeBSD
  `MACHINE` and `MACHINE_ARCH` to give share/mk (`amd64`/`amd64`,
  `arm64`/`aarch64`), and the default compiler target triple for
  cross builds. FreeBSD's own code maps `x86_64` to `amd64` and
  `aarch64` to `arm64` in one place (FB `tools/build/Makefile:
  153-172`). `make.py` configures bmake with a fixed
  `--with-machine=amd64` and a TODO (FB `make.py:116`), which is
  wrong on the Mac; the entry point must set it per host.
- **Native default.** NetBSD takes `MACHINE` from the host only on
  NetBSD (NB 1580-1585). mkfreebase builds for the host by default,
  so the default target is the host's own entry in the table, and
  `-m` names a cross target.
- **Compiler selection.** `-c gcc|clang` in NetBSD chooses which
  compiler to build (NB 1282-1295). In mkfreebase it would only
  select an installed compiler: `CC` from the environment, or a
  cross compiler such as `clang --target=<triple>`, with
  `HOST_CC` kept separate for programs that must run during the
  build (see the next item). make.py's pattern of checking
  `CC`/`CXX`/`CPP` and `XCC`/`XLD` (FB `make.py:296-321`) is the
  closer model.
- **Host tools.** NetBSD builds a full set of `nb*` tools so the
  build never depends on the host's sed, awk or install (NB
  `tools/Makefile:100-130`). mkfreebase needs far less, but not
  nothing:
  - FreeBSD's `install` with `-U -M METALOG` (`usr.bin/xinstall`),
    if unprivileged installs with recorded ownership are wanted; FB
    `Makefile.inc1` builds it as a bootstrap tool (line 2924).
  - Build-time helper programs that some program Makefiles create
    and run, for example `bin/sh` builds `mknodes` and `mksyntax`
    and runs them from `${BTOOLSPATH:U.}` (FB `bin/sh/Makefile:
    37-64`). In a native build they are built with the same
    compiler and run in place. In a cross build they have to be
    built first with the host compiler, which is what FreeBSD's
    `build-tools` stage does. So the entry point needs a
    `build-tools` step for cross builds, done with FreeBSD's own
    `build-tools` targets, not with wrapper Makefiles.
  - Possibly yacc, lex or m4 where the host's differ; to be checked
    per program in steps 12 and 13.
  The tool directory therefore holds bmake, the wrapper, the
  compatibility library for the host (for build-time helpers) and
  a few tools, not a toolchain.
- **Two compatibility libraries, not one.** NetBSD needs
  libnbcompat only for the host (tools). mkfreebase's library is
  linked into the installed programs, built for the target. For a
  cross build it is needed twice: once for the target, and once for
  the host if build-time helpers need it. The design should build
  it per target object directory.
- **`-U` and METALOG.** NetBSD requires `-U` or `-E` for a non-root
  build (NB 2030-2034) because its install sets root ownership.
  FreeBSD has the same mechanism as `-DNO_ROOT` and `METALOG`
  (FB `Makefile.inc1:13, 28-29, 997-1001`) and forces it when the
  host is not FreeBSD (FB `Makefile.inc1:203-213`). For mkfreebase
  the common case is a user installing below `$HOME/.local/mkfb`,
  where files should simply belong to that user. Suggested
  behaviour: as non-root, install with the user's ownership and no
  `chown` (FreeBSD's share/mk sets `BINOWN?=root` and the like,
  `share/mk/bsd.own.mk:168`, so these must be overridden to the
  user, or `-U` used without keeping the METALOG); with `-U`, also
  write a METALOG for
  packagers. To be decided in step 6.
- **`install=DIR` and `DESTDIR`.** NetBSD builds into `DESTDIR` and
  copies sets to the install directory, refusing `/` unless the host
  is the same NetBSD (NB 2153-2171, 3053-3062). mkfreebase's install
  root is `$HOME/.local/mkfb` by default, and the paths compiled
  into programs must follow it (roadmap step 6). So the install
  root is a build-time setting (`-p PREFIX` or similar), and
  `DESTDIR` keeps its usual meaning of a staging directory for
  packagers. Installing to `/` stays allowed, as the requirements
  say, but probably only on an explicit request.
- **Object directory layout.** `-M` (`MAKEOBJDIRPREFIX`) is the
  form FreeBSD's share/mk and make.py already use (FB `make.py:
  279-285`); `-O` (`MAKEOBJDIR` pattern) is NetBSD-specific in its
  `:C` form. Take `-M` and give it a default such as
  `<tree>/../obj-mkfb` or `$HOME/.cache/mkfb/obj`, with the host and
  target in the path.
- **Version.** NetBSD reads `sys/conf/osrelease.sh` (NB 629).
  mkfreebase's version is FreeBSD's `BRANCH` and `REVISION` from
  `sys/conf/newvers.sh` plus the patch level and the project's
  `_N` suffix; the entry point should print it the same way.
- **Reproducible builds** (`-P`, NB 2789-2902). FreeBSD has
  `MK_REPRODUCIBLE_BUILD` (FB `share/mk/bsd.opts.mk:67`). Later, for
  releases; take the idea of using the commit time.

### LEAVE

- **Building a toolchain**: binutils, gcc, LLVM, gdb, `-c` as a
  build choice, `TOOLCHAIN_MISSING`/`EXTERNAL_TOOLCHAIN` checks
  (NB `tools/Makefile:25-58, 132-147`; build.sh 2036-2060). Out of
  scope by the project's rules.
- **`tools/Makefile.host` and the `HOSTPROG` switch.** This is the
  wrapper-Makefile pattern (one small Makefile per tool that
  includes the real one with `.CURDIR` changed) and it depends on
  `bsd.prog.mk` being wrapped in `.ifndef HOSTPROG`, a change in
  NetBSD's share/mk that FreeBSD's does not have. Wrapper
  Makefiles are ruled out, and FreeBSD's own Makefiles already
  build with the host compiler when `CC` is the host compiler.
- **`bsd.host.mk`'s `HOST_*` variables as a second set of tool
  variables.** FreeBSD's share/mk already has the split it needs:
  `CC` for the target and the host-side variables used by
  `Makefile.inc1` and `tools/build/mk` for bootstrap tools. Use
  those, and add only what is missing, in the project's own files.
- **`tools/Makefile.nbincludes`**: copies NetBSD kernel headers for
  disk-image tools. Not needed for a userland that runs on the
  target.
- **Kernel, modules, sets, release media, images, X11, rump, pkgsrc
  operations** (NB 2369-2782 and the operation list). Not in scope.
  Ports later, if at all, are a separate design.
- **The `nb` prefix on tool names.** NetBSD's tools are installed
  next to the host's own and must not shadow them. mkfreebase's
  programs are the product and keep their real names inside the
  install root. The prefix may still be useful for the handful of
  build-time tools in the tool directory; a minor choice.
- **`MAKECONF` default of `/etc/mk.conf`** (NB 1993-2020). A
  per-user build should not read a system-wide file by default; a
  `mk.conf` in the tree or in the object directory is enough.
  FreeBSD's equivalents are `/etc/make.conf` and `/etc/src.conf`,
  which make.py does not mention (no match for either name in FB
  `tools/build/make.py`); mkfreebase should set `MAKECONF` and
  `SRCCONF` to its own files, or to `/dev/null`.
- **The `getopt(1)` fallback** (NB 1244-1257). Every shell that
  passes the self-test has `getopts`; POSIX requires it.
- **The `PATH` must be absolute check** (NB 1632-1649). Harmless,
  but the CLAUDE.md test with a minimal `PATH` already covers the
  real risk; optional.

## 3. libnbcompat and libegacy

### 3.1 Purpose and scope

Both libraries exist to build tools that run on the build host, not
programs that are installed for users. libnbcompat
(`tools/compat/Makefile:3-30`) lets NetBSD's tools build on many
hosts. libegacy (FB `tools/build/Makefile`) lets FreeBSD's bootstrap
tools build on older FreeBSD, Linux and macOS. In mkfreebase the
library is linked into installed programs, so run-time behaviour,
not only compiling, matters (for example `getopt` and `fts`
semantics). Neither library was written to that standard. Not
checked further here; it is roadmap steps 2 and 13.

### 3.2 What libnbcompat has that libegacy lacks

From `tools/compat/Makefile:7-30` and the `.PATH` lines (45-68),
compared with FB `tools/build/Makefile:60-290`:

- `fts` (libegacy relies on the host's; on musl it adds `-lfts`,
  FB `tools/build/mk/Makefile.boot:52-55`);
- `glob`, and a full POSIX `regex` (`regcomp`, `regexec`,
  `regerror`, `regfree`);
- hash functions: md2, md4, md5, rmd160, sha1, sha2 with the `*hl`
  helpers (FreeBSD builds `libmd` as a separate legacy library
  instead, FB `Makefile.boot:22`, so this is a difference of
  packaging, not of coverage, for md5 and sha);
- `mkstemp`, `mkstemps`, `mkdtemp`, `gettemp`;
- `strsuftoll`, `strtoi`, `strtou`, `strtoll`, `atoll`;
- the `e*` wrappers (`efun.c`: `emalloc`, `estrlcpy` and others);
- `rb.c` (red-black trees), `cdbr`/`cdbw`, `mi_vector_hash`;
- `shquote`, `snprintb`, `stat_flags` (NetBSD's equivalent of
  FreeBSD's `strtofflags`, which libegacy has);
- `pw_scan`, `setgroupent`, `setpassent`, `pwcache` (libegacy has
  `pwcache` only when the host lacks it);
- `lchflags`, `lchmod`, `lchown`, `issetugid`, `flock`, `pread`,
  `pwrite`, `fpurge`, `putc_unlocked`, `getline`, `dprintf`,
  `setenv`, `snprintf`, `strsep`, `strcasestr`, `strndup`,
  `strnlen`, `basename`, `dirname`, `random`
  (many of these are for old hosts and are present on Fedora and
  current macOS);
- `vis`/`unvis` always (libegacy only if the host lacks `strsvis`).

### 3.3 What libegacy has that libnbcompat lacks

From FB `tools/build/Makefile` and `tools/build/cross-build/`:

- Capsicum and libcasper: `capsicum_stubs.c`, `subr_capability.c`,
  `capsicum_helpers.h`, `libcasper.h`, the `cap_fileargs` and
  `cap_net` headers (126-135, 274-283, 292-293). FreeBSD programs
  need these; NetBSD has no Capsicum.
- `arc4random` and `arc4random_uniform` with FreeBSD's ChaCha20
  code (147-151, 262-264);
- `expand_number`, `fparseln` (libutil, 266-270), `closefrom`,
  `fgetln` and `fgetwln` fallbacks, `getprogname`/`setprogname`
  (`progname.c`), `secure_getenv` and `mempcpy` on macOS, `fls*` on
  Linux, `strtofflags`, `stringlist`, `setmode`, `mergesort`,
  `reallocf`, `rpmatch` (206-260);
- `utimensat`/`futimens`, `explicit_bzero`, `fspacectl` when the
  host lacks them (96-124);
- `getopt`/`getopt_long` always, renamed to `__freebsd_getopt` to
  get FreeBSD's semantics on glibc
  (`cross-build/include/common/getopt.h:38-51`);
- FreeBSD's Berkeley DB, renamed to `__freebsd_dbopen`
  (200-205, `common/db.h:39`);
- a stub `sysctl` (`fake_sysctl.c`);
- many FreeBSD headers copied into the legacy include tree:
  `sys/queue.h`, `sys/tree.h`, `sys/sbuf.h`, `nv.h`, `bitstring.h`,
  `stdckdint.h`, ELF headers and others (142-401), and the
  per-system wrapper headers in `cross-build/include/{common,linux,
  mac}` (27, 35 and 12 files).

The FreeBSD legacy stage also builds other libraries next to
libegacy (`libmd`, `libnv`, `libsbuf`, `liby`, `libl`, `libz`,
`libelf`, `libdwarf`; FB `Makefile.boot:15-30`). Comparing libegacy
alone understates FreeBSD's coverage.

### 3.4 Difference in approach

- **Feature tests.** libnbcompat runs an autoconf `configure`
  (`tools/compat/configure.ac`, 370 lines) at build time with
  `HOST_CC` (`tools/compat/Makefile:87-94`). It checks headers,
  types, struct members, declarations and functions by compiling
  and linking (configure.ac:62-341), and even runs a test program
  for a broken `fparseln` (307-341). The results go into
  `nbtool_config.h` and `defs.mk`. The generated `configure` is
  checked in, so building needs no autoconf; changing it does
  (`regen` target, Makefile:173-176). It also requires zlib
  (configure.ac:68-71).
  libegacy does no compile tests. It runs `grep -c` on the host's
  header files under `HOST_INCLUDE_ROOT` (`/usr/include`, or the
  macOS SDK path) to decide whether to add a source file (FB
  `tools/build/Makefile:65-135, 230-233`), plus fixed lists per
  system under `.if ${.MAKE.OS} == "Linux"` and `"Darwin"`
  (224-260). This is fast and needs nothing but bmake, but it tests
  text, not what the compiler sees: it ignores the compiler's own
  include path, feature macros, a sysroot, and libraries (a
  declaration in a header does not prove the symbol links). For a
  cross build it inspects the build host's headers, not the
  target's. Both are serious for mkfreebase, whose cross builds and
  future targets (musl, Android) do not have their headers in the
  build host's `/usr/include`.
- **Guarding the replacement code.** libnbcompat compiles every
  source unconditionally; each source tests the configure result
  inside (for example NB `common/lib/libc/string/strlcpy.c:21, 47`,
  `#if !HAVE_STRLCPY`). libegacy adds a source only when needed.
- **How programs see the replacements.** NetBSD's programs opt in:
  159 files under NB `bin/` and `usr.bin/` contain
  `#if HAVE_NBTOOL_CONFIG_H` / `#include "nbtool_config.h"`
  (for example `bin/cat/cat.c:35-36`), and `nbtool_config.h` ends
  by including `compat_defs.h` (1420 lines of declarations, renames
  and macros). FreeBSD's own programs do not contain that hook
  (only 5 files under FB `bin/`, `sbin/`, `usr.bin/`, `usr.sbin/`
  do, all in `usr.sbin/makefs`, which came from NetBSD). libegacy
  instead puts wrapper headers ahead of the system ones with `-I`
  (FB `Makefile.boot:1, 47-76`) and the wrappers add to the real
  header with `#include_next` (53 such files; for example
  `common/string.h`). That needs no change to the programs, which
  is what mkfreebase's rule of unmodified sources requires.
  `#include_next` is a GCC and Clang extension, which is acceptable
  since only those compilers are targets.
- **Name clashes.** Both rename where the host has an incompatible
  function of the same name: NetBSD with `__nbcompat_` macros
  (`compat_defs.h:462-493`), FreeBSD with `__freebsd_` macros
  (`getopt.h`, `db.h`).

**Conclusion for step 6:** take FreeBSD's header-shadowing approach
(no source changes), and replace the `grep` of host headers with
real compile-and-link tests run with the target compiler and
sysroot, recorded in a generated header and a make fragment in the
object directory, as libnbcompat's `nbtool_config.h` and `defs.mk`
are. Whether those tests are written as a small sh script, as bmake
rules, or as an autoconf `configure` (a GPL-licensed tool producing
output under a permissive exception) is question 3 below.

## 4. Questions for the build design

Open when this study was written; all were decided on 2026-12-19
(`notes/decisions.md`, "Decisions" and "Build design").

1. **Shell features.** NetBSD's build.sh requires `local`, which is
   not POSIX, and rejects shells without it (NB 92-104). The
   project's rule is POSIX sh. Should the entry point avoid `local`
   (and so run under any POSIX shell, including ksh93), or accept it
   as NetBSD does (every shell on the two first targets has it:
   bash 3.2 behind macOS `/bin/sh` by default, bash on Fedora)? Note
   that FreeBSD's cross build links `/bin/bash` as the build's `sh` on
   Linux and macOS (FB `tools/build/Makefile:443-446`), and that
   FreeBSD's own `bin/sh` is one of the programs mkfreebase builds.
2. **Unprivileged installs.** Should a non-root install into
   `$HOME/.local/mkfb` simply install files owned by the user, with
   a METALOG only on request (`-U`), or always run as `-DNO_ROOT`
   with a METALOG, as FreeBSD forces on non-FreeBSD hosts
   (FB `Makefile.inc1:203-213`)?
3. **Feature tests.** Which form for the compatibility library's
   host tests: a sh script run by the entry point, bmake rules, or
   an autoconf `configure` checked in as NetBSD does? Autoconf is
   GPL, its generated scripts carry a permissive exception; the
   other two forms need no third-party tool.
4. **Target names.** What should a target be called on the command
   line: a FreeBSD-style `MACHINE_ARCH` plus a system
   (`linux-amd64`, `darwin-aarch64`), the compiler's triple
   (`x86_64-linux-gnu`, `aarch64-apple-darwin`), or both through
   aliases as NetBSD's table allows?
5. **Option letters.** Keep NetBSD's letters where the meaning is
   the same (`-m`, `-a`, `-M`, `-D`, `-T`, `-U`, `-u`, `-j`, `-n`,
   `-V`, `-Z`), so that people who know build.sh can use it, or
   choose new ones? The install root needs a new option either way.
6. **Default object directory.** Inside the checkout but ignored
   (`obj/<host>-<target>`), next to it, or under `$HOME/.cache`?

## 5. Not confirmed

- That `bsd.host.mk:52` is a typo with the effect described, and
  that it is the cause of the README's remark about M1 Macs. Read,
  not run.
- That FreeBSD's per-program Makefiles honour a plain `CC` for a
  native build on Linux and macOS without further settings. Roadmap
  step 2 found that they do on Linux through FreeBSD's
  `tools/build/mk` wrappers (`notes/freebsd-cross-build.md`,
  section 4); macOS is not yet tried.
- Which programs of the coreutils group need build-time helper
  programs or the host's yacc, lex or m4 (steps 7, 12, 13).
- Whether FreeBSD's `xinstall` builds and works as `-U -M METALOG`
  on Linux and macOS outside `buildworld` (it is built there as a
  bootstrap tool, FB `Makefile.inc1:2924`).
