#!/bin/sh
#
# Copyright (c) 2026 Rob Musial
# Author: Rob Musial <rob@musials.net>
# SPDX-License-Identifier: BSD-2-Clause
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions are met:
#
# 1. Redistributions of source code must retain the above copyright notice, this
#    list of conditions and the following disclaimer.
#
# 2. Redistributions in binary form must reproduce the above copyright notice,
#    this list of conditions and the following disclaimer in the documentation
#    and/or other materials provided with the distribution.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
# AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
# IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
# DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
# FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
# DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
# SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
# CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
# OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
# OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
#
# build.sh: the entry point of mkfreebase, modelled on NetBSD's
# build.sh.  It bootstraps FreeBSD's bmake, builds the compatibility
# library and FreeBSD's libraries into a stage directory, and builds
# and installs FreeBSD's programs with their own Makefiles and
# FreeBSD's own share/mk, for the host.
#
# Run "build.sh -h" for the options and operations.  The design is in
# notes/build-design.md.

# The shell must have local and $(...); POSIX sh with local is the
# rule (decided 2026-12-19).  Test it, and re-run under another shell
# if this one fails.
if [ "${1:-}" != "--no-re-exec" ] && ! (eval 'f() { local v=2; }; v=1; f && test "$v" = 1 && test "$(echo x)" = x') 2>/dev/null; then
	for sh in bash ksh mksh dash; do
		if command -v "$sh" >/dev/null 2>&1; then
			exec "$sh" "$0" --no-re-exec "$@"
		fi
	done
	echo "build.sh: no shell with 'local' found" >&2
	exit 1
fi
[ "${1:-}" = "--no-re-exec" ] && shift

progname=build.sh

die()
{
	echo "$progname: $*" >&2
	exit 1
}

note()
{
	echo "===> $*"
}

# run command...: run it, or print it with -n.
run()
{
	if [ -n "$dryrun" ]; then
		echo "$*"
	else
		"$@"
	fi
}

usage()
{
	cat <<USAGE
usage: $progname [-hnU] [-D destdir] [-j jobs] [-M objdir] [-m target]
                [-p root] [-V var=value] [-Z var] operation ...

Options:
  -D destdir   stage the install below destdir (for packagers)
  -h           this help
  -j jobs      parallel jobs (default: number of CPUs)
  -M objdir    object directory (default: obj/<host>-<target>)
  -m target    target, a triple or an alias (default: the host); for
               another CPU, CC and CXX name the cross compiler, STRIP
               its strip (default llvm-strip or eu-strip), and HOST_CC
               and HOST_CXX the host's compiler (default cc and c++)
  -n           show what would be done
  -p root      install root (default: \$HOME/.local/mkfb)
  -U           also write a METALOG with FreeBSD's ownership and modes
  -V var=value set a make variable in the environment
  -Z var       unset a make variable

Operations, run in order:
  tools            bootstrap bmake and the build's own tools
  stage            build the compatibility library and FreeBSD's
                   libraries into the stage directory
  build[=group]    build the group's programs (default group: the
                   tarball's own, or coreutils in a checkout)
  install[=group]  install the group below the install root
  tests[=group]    build the group's tests and FreeBSD's ATF
  test[=group]     run the group's tests against the installed programs
  notices[=group]  write the group's NOTICES file from its build
  manifest[=group] add the FreeBSD sources this build read to the
                   manifest of the group's release
  version          print the version of a release from these sources
  makewrapper      write the bmake wrapper and print its path
  show-params      print the settings
  list-targets     print the targets
  list-groups      print the groups
  bmake-tests      run the unit tests of the bootstrapped bmake
  check-patches    check that every patch in patches/ applies

The exit status is 0 when every operation succeeded, and 1 when a
directory did not build or a test case failed.
USAGE
	exit "${1:-0}"
}

# Targets: triple, aliases, system, FreeBSD MACHINE and MACHINE_ARCH.
targets()
{
	cat <<TARGETS
x86_64-linux-gnu	linux-amd64	Linux	amd64	amd64
aarch64-linux-gnu	linux-arm64	Linux	arm64	aarch64
aarch64-apple-darwin	darwin-arm64,macos-arm64	Darwin	arm64	aarch64
x86_64-apple-darwin	darwin-amd64,macos-amd64	Darwin	amd64	amd64
x86_64-unknown-freebsd	freebsd-amd64	FreeBSD	amd64	amd64
aarch64-unknown-freebsd	freebsd-arm64	FreeBSD	arm64	aarch64
x86_64-unknown-netbsd	netbsd-amd64	NetBSD	amd64	amd64
aarch64-unknown-netbsd	netbsd-arm64	NetBSD	arm64	aarch64
x86_64-unknown-openbsd	openbsd-amd64	OpenBSD	amd64	amd64
aarch64-unknown-openbsd	openbsd-arm64	OpenBSD	arm64	aarch64
TARGETS
}

# find_target name: print the table line for a triple or an alias.
find_target()
{
	local name="$1"
	targets | awk -F '\t' -v n="$name" '
	    { split($2, a, ","); for (i in a) if (a[i] == n) { print; exit } }
	    $1 == n { print; exit }'
}

host_target()
{
	local os m
	os=$(uname -s)
	m=$(uname -m)
	# NetBSD's uname -m is the port (evbarm), -p the CPU (aarch64).
	[ "$m" != evbarm ] || m=$(uname -p)
	case $m in
	x86_64|amd64)	m=amd64 ;;
	aarch64|arm64)	m=arm64 ;;
	*)		die "unsupported host CPU: $m" ;;
	esac
	targets | awk -F '\t' -v os="$os" -v m="$m" \
	    '$3 == os && $4 == m { print $1; exit }'
}

ncpu()
{
	getconf _NPROCESSORS_ONLN 2>/dev/null ||
	    sysctl -n hw.ncpu 2>/dev/null || echo 1
}

# Clean the environment, as NetBSD's build.sh does.
unset C_INCLUDE_PATH CPLUS_INCLUDE_PATH MAKEFLAGS MAKEOBJDIR \
    MAKEOBJDIRPREFIX MAKESYSPATH OBJTOP SRCTOP
LC_ALL=C
export LC_ALL

top=$(cd "$(dirname "$0")" && pwd -P) || die "cannot find the source tree"
src=$top/upstream/freebsd
[ -f "$src/share/mk/bsd.prog.mk" ] ||
    die "$src: no FreeBSD sources (git submodule update --init --depth 1)"

destdir=
dryrun=
jobs=$(ncpu)
objdir=
target=
root=${HOME:?}/.local/mkfb
metalog=
makevars=

while getopts "D:hj:M:m:np:UV:Z:" opt; do
	case $opt in
	D)	destdir=$OPTARG ;;
	h)	usage 0 ;;
	j)	jobs=$OPTARG ;;
	M)	objdir=$OPTARG ;;
	m)	target=$OPTARG ;;
	n)	dryrun=1 ;;
	p)	root=$OPTARG ;;
	U)	metalog=1 ;;
	V)	case $OPTARG in
		[A-Za-z_]*=*) makevars="$makevars
$OPTARG" ;;
		*) die "-V needs var=value" ;;
		esac ;;
	Z)	makevars="$makevars
-$OPTARG" ;;
	*)	usage 64 ;;
	esac
done
shift $((OPTIND - 1))
[ $# -gt 0 ] || usage 64

host=$(host_target)
[ -n "$host" ] || die "unsupported host: $(uname -s) $(uname -m)"
[ -n "$target" ] || target=$host
tline=$(find_target "$target")
[ -n "$tline" ] || die "unknown target: $target (see list-targets)"
target=$(echo "$tline" | cut -f 1)
talias=$(echo "$tline" | cut -f 2 | cut -d , -f 1)
tos=$(echo "$tline" | cut -f 3)
machine=$(echo "$tline" | cut -f 4)
machine_arch=$(echo "$tline" | cut -f 5)
halias=$(find_target "$host" | cut -f 2 | cut -d , -f 1)
# A cross build: the build tools are built for the host by a native
# build in the object directory's host/ (with HOST_CC and HOST_CXX,
# default cc and c++), everything else with CC and CXX, the cross
# compiler.  The compatibility library chooses its sources by the
# host's system (.MAKE.OS), so the two systems must be the same.
cross=
if [ "$target" != "$host" ]; then
	cross=1
	[ "$(find_target "$host" | cut -f 3)" = "$tos" ] ||
	    die "cross builds to another system ($host to $target) are not supported"
	[ -n "${CC:-}" ] && [ -n "${CXX:-}" ] ||
	    die "a cross build needs CC and CXX, the cross compiler for $target"
	# The host's strip(1) may read only its own CPU's files;
	# llvm-strip and elfutils' eu-strip read any.
	if [ -z "${STRIP:-}" ]; then
		for STRIP in llvm-strip eu-strip ""; do
			[ -z "$STRIP" ] || ! command -v "$STRIP" >/dev/null ||
			    break
		done
		[ -n "$STRIP" ] ||
		    die "a cross build needs STRIP, a strip(1) for $target"
	fi
	crossstrip=$STRIP
fi
# share/mk's STRIP is install(1)'s flag (-s), not a program; a cross
# build passes its strip(1) as STRIPBIN.
unset STRIP

case $root in
/*)	;;
*)	die "-p: the install root must be an absolute path" ;;
esac
root=${root%/}
[ -n "$root" ] || root=/
case $destdir in
''|/*)	;;
*)	die "-D: destdir must be an absolute path" ;;
esac

[ -n "$objdir" ] || objdir=$top/obj/$halias-$talias
mkdir -p "$objdir" || die "cannot create $objdir"
objdir=$(cd "$objdir" && pwd -P)
case $objdir/ in
"$src"/*) die "the object directory must not be inside upstream/freebsd" ;;
esac

# The paths go into MAKEFLAGS, compiler options and FreeBSD's make
# files, which split them at white space.
case "$top$objdir$root$destdir" in
*" "*|*"	"*)
	die "white space in a path is not supported (source tree, -M, -p, -D)" ;;
esac

tooldir=$objdir/tools
hostobj=
[ -z "$cross" ] || { hostobj=$objdir/host; tooldir=$hostobj/tools; }
stage=$objdir/stage
makeobj=$objdir/o
wrapper=$objdir/tools/bin/bmake-$talias
bmake=$tooldir/bin/bmake

# FreeBSD libraries that are built shared and installed below the
# install root, as on FreeBSD, because programs load them at run time:
# stdbuf(1) preloads libstdbuf into the command it runs.  Every other
# FreeBSD library is static, in the stage only (mk/bsd.lib.mk).
shared_libs="lib/libstdbuf"

# FreeBSD's programs that op_tools builds for the build itself,
# because the host's differ or are missing.  strfile, which fortune's
# data files need, and services_mkdb, which makes services.db when the
# configuration is installed, are among FreeBSD's bootstrap tools: in a
# cross build the group's own run only on the target.  awk runs
# getconf's generator scripts, which BusyBox's awk (Alpine) rejects.
# op_manifest puts their sources in every release.
build_tools="usr.bin/mktemp usr.bin/gencat usr.bin/sed usr.bin/jot
    usr.bin/cap_mkdb usr.bin/fortune/strfile usr.sbin/services_mkdb
    usr.bin/awk"

# The bmake environment, one variable per line; the wrapper is written
# from it.
makeenv()
{
	cat <<ENV
MAKEFLAGS=-m $top/mk -m $src/share/mk
MACHINE=$machine
MACHINE_ARCH=$machine_arch
MAKEOBJDIRPREFIX=$makeobj
MK_AUTO_OBJ=yes
SRCCONF=$top/mk/src.conf
__MAKE_CONF=/dev/null
MKFB_TOP=$top
MKFB_FREEBSD_MK=$src/share/mk
MKFB_STAGE=$stage
MKFB_ROOT=${root%/}
MKFB_SHARED_LIBS=$shared_libs
MKFB_TARGET=$target
MKFB_HOSTCONF=$stage/src.conf.host
PATH=$tooldir/bin:${PATH}
ENV
	[ -z "${CC:-}" ] || echo "CC=$CC"
	[ -z "${CXX:-}" ] || echo "CXX=$CXX"
	# FreeBSD's install(1) strips with STRIPBIN; in a cross build the
	# host's strip may not read the target's files.
	[ -z "$cross" ] || echo "STRIPBIN=$crossstrip"
	if [ -x "$tooldir/bin/install" ]; then
		echo "INSTALL=$tooldir/bin/install"
	else
		echo "INSTALL=sh $src/tools/install.sh"
	fi
	printf '%s\n' "$makevars" | grep -v '^$' || true
}

# shell_quote word: quote for sh.
shell_quote()
{
	printf "'%s'" "$(printf '%s' "$1" | sed "s/'/'\\\\''/g")"
}

write_wrapper()
{
	local line var
	mkdir -p "${wrapper%/*}"
	{
		echo "#!/bin/sh"
		echo "# Written by mkfreebase's build.sh for $target."
		echo "exec env -u 'BASH_FUNC_which%%' -u 'BASH_FUNC_module%%' \\"
		makeenv | while IFS= read -r line; do
			case $line in
			-*)	echo "    -u $(shell_quote "${line#-}") \\" ;;
			*)	var=${line%%=*}
				echo "    $var=$(shell_quote "${line#*=}") \\" ;;
			esac
		done
		echo "    $(shell_quote "$bmake") \"\$@\""
	} > "$wrapper.tmp" && chmod +x "$wrapper.tmp" &&
	    mv "$wrapper.tmp" "$wrapper"
}

# mk dir [args]: run the wrapper in a directory of FreeBSD's tree.
mk()
{
	local d="$1"
	shift
	(cd "$src/$d" && run "$wrapper" "$@") || die "$d: $* failed"
}

# 1. tools: bmake from FreeBSD's contrib/bmake, then FreeBSD's install.
bootstrap_bmake()
{
	local bsrc="$src/contrib/bmake" bdir="$tooldir/bmake-build" args want have
	want=$(sh -c '. "$0/VERSION"; echo $_MAKE_VERSION' "$bsrc")
	args="--with-default-sys-path=$top/mk:$src/share/mk"
	args="$args --with-machine=$machine --with-machine_arch=$machine_arch"
	args="$args --without-filemon --prefix=$tooldir"
	have=
	if [ -x "$bmake" ] && [ -f "$tooldir/.bmake-config" ] &&
	    [ "$(cat "$tooldir/.bmake-config")" = "$want $args" ]; then
		return 0
	fi
	note "bootstrapping bmake $want"
	[ -n "$dryrun" ] && { echo "sh $bsrc/boot-strap $args"; return 0; }
	rm -rf "$bdir"
	mkdir -p "$bdir"
	# boot-strap's build and install operations always run bmake's
	# unit tests.  On macOS the "export" test fails only because the
	# system adds __CF_USER_TEXT_ENCODING to the environment of every
	# process, so configure and compile here, install the program by
	# hand and leave the tests to "build.sh bmake-tests".  The default
	# system path points at FreeBSD's share/mk, so bmake's own mk files
	# are not needed.
	# shellcheck disable=SC2086
	(cd "$bdir" && sh "$bsrc/boot-strap" op=configure $args \
	    > boot-strap.log 2>&1 &&
	    cd ./*/ && [ -f make-bootstrap.sh ] &&
	    sh ./make-bootstrap.sh >> ../boot-strap.log 2>&1 &&
	    mkdir -p "$tooldir/bin" &&
	    cp bmake "$tooldir/bin/bmake.new" &&
	    mv -f "$tooldir/bin/bmake.new" "$bmake") ||
	    die "bmake bootstrap failed; see $bdir/boot-strap.log"
	echo "$want $args" > "$tooldir/.bmake-config"
}

# check_inputs: the objects depend on the compatibility headers and
# the project's make files in ways bmake's dependency files do not
# all record (libraries built before a header changed).  When any file
# of compat/, mk/ or patches/ or the install root changes, start the
# objects afresh.
check_inputs()
{
	local sum old t
	# The install root is compiled in (MKFB_ROOT: paths.h, stdbuf's
	# library), so a build for another root starts again too.
	sum=$({ cd "$top" && find compat mk patches -type f | LC_ALL=C sort |
	    xargs cksum; echo "root=$root"; } | cksum)
	old=$(cat "$objdir/.inputs" 2>/dev/null || true)
	[ "$sum" = "$old" ] && return 0
	if [ -n "$old" ]; then
		# Everything but bmake was built with libmkfb and mk/: the
		# objects, the staged libraries and the build tools.
		note "compat/, mk/, patches/ or the install root changed:" \
		    "rebuilding everything but bmake"
		run rm -rf "$makeobj" "$stage"
		# A cross build's tools are the host build's, which looks
		# after them itself.
		[ -n "$cross" ] ||
		for t in install mtree yacc m4 lex sh $build_tools; do
			run rm -f "$tooldir/bin/${t##*/}"
		done
	fi
	[ -n "$dryrun" ] || echo "$sum" > "$objdir/.inputs"
}

# host_build op...: in a cross build, run build.sh for the host, with
# the host's compiler, in the object directory's host/.
host_build()
{
	env CC="${HOST_CC:-cc}" CXX="${HOST_CXX:-c++}" \
	    sh "$top/build.sh" -j "$jobs" -M "$hostobj" -p "$root" "$@"
}

# cross_helpers dir: in a cross build, the programs that dir's Makefile
# builds and runs during the build (its build-tools target: sh's
# mknodes, ncurses' make_keys) are built for the host, as FreeBSD's
# buildworld builds them first in the host's environment: in the
# target's object directory, with the host's compiler, stage and
# libmkfb (the wrapper bmake-helpers).  The target's build then finds
# them, and the headers they needed, up to date.
cross_helpers()
{
	local d="$1" hw="$objdir/tools/bin/bmake-helpers"
	[ -n "$cross" ] || return 0
	grep -q '^build-tools:' "$src/$d/Makefile" 2>/dev/null || return 0
	if [ ! -x "$hw" ]; then
		(stage=$hostobj/stage target=$host wrapper=$hw \
		    CC=${HOST_CC:-cc} CXX=${HOST_CXX:-c++} write_wrapper) ||
		    return 1
	fi
	(cd "$src/$d" && "$hw" build-tools)
}

op_tools()
{
	if [ -n "$cross" ]; then
		note "the build tools, for the host ($host)"
		host_build tools || die "the build tools for $host failed"
	else
		bootstrap_bmake
	fi
	check_inputs
	# After check_inputs, which can remove FreeBSD's install(1): the
	# wrapper names it only when it exists.
	write_wrapper
	op_stage_base
	if [ -n "$cross" ]; then
		# The libraries that a native build stages with its tools
		# (install, mtree) and FreeBSD's libraries then use
		# (liblzma includes libmd's <sha256.h>), for the target.
		for l in libmd libnetbsd; do
			[ -f "$stage/usr/lib/$l.a" ] && continue
			note "stage: FreeBSD's lib/$l"
			apply_patches "lib/$l"
			mk "lib/$l" -j "$jobs" MK_MAN=no all
			mk "lib/$l" MK_MAN=no DESTDIR="$stage" install
		done
	else
		native_tools
	fi
	mtree_dirs BSD.usr.dist "$stage/usr"
	mtree_dirs BSD.include.dist "$stage/usr/include"
	for l in ${need_libs:-}; do
		note "stage: FreeBSD's lib/$l (the host has none)"
		apply_patches "lib/$l"
		mk "lib/$l" -j "$jobs" MK_MAN=no all
		mk "lib/$l" MK_MAN=no DESTDIR="$stage" install
	done
	need_libs=
	[ -n "$cross" ] || native_sh
}

# native_tools: FreeBSD's tools that the build runs, for this host.
native_tools()
{
	local d t
	if [ ! -x "$tooldir/bin/install" ]; then
		note "FreeBSD's install(1) for the build"
		apply_patches lib/libmd
		mk lib/libmd -j "$jobs" MK_MAN=no all
		mk lib/libmd MK_MAN=no DESTDIR="$stage" install
		apply_patches usr.bin/xinstall
		mk usr.bin/xinstall -j "$jobs" all
		run cp "$("$wrapper" -C "$src/usr.bin/xinstall" -V '${.OBJDIR}')/xinstall" \
		    "$tooldir/bin/install" || die "cannot copy FreeBSD's install"
		write_wrapper
	fi
	if [ ! -x "$tooldir/bin/mtree" ]; then
		note "FreeBSD's mtree(8) for the build"
		apply_patches lib/libnetbsd
		mk lib/libnetbsd -j "$jobs" MK_MAN=no all
		mk lib/libnetbsd MK_MAN=no DESTDIR="$stage" install
		apply_patches usr.sbin/nmtree
		mk usr.sbin/nmtree -j "$jobs" all
		run cp "$("$wrapper" -C "$src/usr.sbin/nmtree" -V '${.OBJDIR}')/mtree" \
		    "$tooldir/bin/mtree" || die "cannot copy FreeBSD's mtree"
	fi
	if [ ! -x "$tooldir/bin/yacc" ]; then
		# FreeBSD's byacc, for programs with grammars (expr and
		# others); the host's yacc may be missing or need more
		# (on macOS it is bison and needs Xcode).
		note "FreeBSD's yacc(1) for the build"
		apply_patches usr.bin/yacc
		mk usr.bin/yacc -j "$jobs" all
		run cp "$("$wrapper" -C "$src/usr.bin/yacc" -V '${.OBJDIR}')/yacc" \
		    "$tooldir/bin/yacc" || die "cannot copy FreeBSD's yacc"
	fi
	if [ ! -x "$tooldir/bin/m4" ] || [ ! -x "$tooldir/bin/lex" ]; then
		# FreeBSD's m4(1) and lex(1), bootstrapped as FreeBSD's
		# Makefile.inc1 does: m4 from tools/build/bootstrap-m4,
		# with its scanner already generated, and lex from its
		# generated parser and scanner ("make bootstrap").  lex
		# runs m4.  The host may have neither (Debian, Alpine,
		# Fedora without flex), and m4, dma and lex itself need
		# them.
		note "FreeBSD's m4(1) and lex(1) for the build"
		apply_patches lib/libopenbsd
		mk lib/libopenbsd -j "$jobs" all
		mk tools/build/bootstrap-m4 -j "$jobs" all
		run cp "$("$wrapper" -C "$src/tools/build/bootstrap-m4" -V '${.OBJDIR}')/m4" \
		    "$tooldir/bin/m4" || die "cannot copy FreeBSD's m4"
		apply_patches usr.bin/lex
		mk usr.bin/lex bootstrap
		mk usr.bin/lex -j "$jobs" lex
		run cp "$("$wrapper" -C "$src/usr.bin/lex" -V '${.OBJDIR}')/lex" \
		    "$tooldir/bin/lex" || die "cannot copy FreeBSD's lex"
	fi
	# FreeBSD's mktemp(1) and gencat(1), which the Makefiles of sh
	# (mktemp -t) and bc (its UTF-8 catalogs) run, and sed(1), which
	# share/mk's tap.test.mk runs without a script to copy a test
	# (GNU sed then prints its usage), jot(1), which
	# usr.bin/mkimg/tests runs to make its data, and cap_mkdb(1),
	# which share/termcap runs to make termcap.db; the host's differ
	# or are missing.
	for d in $build_tools; do
		t=${d##*/}
		[ -x "$tooldir/bin/$t" ] && continue
		note "FreeBSD's $t(1) for the build"
		# Patched first: the group's build reuses these objects,
		# and would not see a patch applied after them (jot).
		apply_patches "$d"
		mk "$d" -j "$jobs" all
		run cp "$("$wrapper" -C "$src/$d" -V '${.OBJDIR}')/$t" \
		    "$tooldir/bin/$t" || die "cannot copy FreeBSD's $t"
	done
}

# native_sh: FreeBSD's sh(1) for the build, after the staged libraries.
native_sh()
{
	if [ ! -x "$tooldir/bin/sh" ]; then
		# FreeBSD's sh(1), after libedit, which it links: the
		# scripts that FreeBSD's Makefiles run as "sh script"
		# rely on it (ncurses' MKfallback.sh shifts past its
		# arguments, which ends dash), and the host's sh may be
		# dash (Debian, Ubuntu) or BusyBox's (Alpine).
		note "FreeBSD's sh(1) for the build"
		apply_patches bin/sh
		mk bin/sh -j "$jobs" all
		run cp "$("$wrapper" -C "$src/bin/sh" -V '${.OBJDIR}')/sh" \
		    "$tooldir/bin/sh" || die "cannot copy FreeBSD's sh"
	fi
}

# mtree_dirs spec dir: create the directories of one mtree
# specification below dir.
mtree_dirs()
{
	run mkdir -p "$2" &&
	    run "$tooldir/bin/mtree" -deUW -N "$src/etc" \
	    -f "$src/etc/mtree/$1" -p "$2" > /dev/null ||
	    die "mtree $1 in $2 failed"
}

# 2. stage: FreeBSD's tools/build (libegacy and its headers), the
# feature tests and the compatibility library.
op_stage_base()
{
	local f d h
	if [ ! -f "$stage/usr/lib/libegacy.a" ]; then
		note "stage: FreeBSD's tools/build (libegacy)"
		run mkdir -p "$stage/usr/include" "$stage/usr/lib"
		mk tools/build MK_MAN=no DESTDIR="$stage" installdirs
		mk tools/build MK_MAN=no DESTDIR="$stage" includes
		mk tools/build -j "$jobs" MK_MAN=no MK_INCLUDES=no all
		mk tools/build MK_MAN=no MK_INCLUDES=no DESTDIR="$stage" install
	fi
	# The headers of the other Casper services, which libegacy does
	# not install (it has cap_fileargs and cap_net).  Without
	# WITH_CASPER they are inline calls of the plain functions
	# (mkfb.post.mk), which the programs then use without a sandbox.
	for h in cap_dns cap_grp cap_netdb cap_pwd cap_sysctl cap_syslog; do
		[ -f "$stage/usr/include/casper/$h.h" ] && continue
		run mkdir -p "$stage/usr/include/casper" &&
		    run cp "$src/lib/libcasper/services/$h/$h.h" \
		    "$stage/usr/include/casper/$h.h" ||
		    die "cannot stage casper/$h.h"
	done
	# FreeBSD's BSM audit headers (include/Makefile installs sys/bsm
	# as /usr/include/bsm), for FreeBSD's libbsm (OpenSSH's sshd).
	# macOS has them; on Linux, NetBSD and OpenBSD
	# compat/include/common/bsm/mkfb_audit.h stands in for audit.h.
	if [ "$tos" = Linux ] || [ "$tos" = NetBSD ] || [ "$tos" = OpenBSD ]; then
		for f in "$src"/sys/bsm/*.h; do
			case ${f##*/} in
			audit.h)	continue ;;
			esac
			[ -f "$stage/usr/include/bsm/${f##*/}" ] && continue
			run mkdir -p "$stage/usr/include/bsm" &&
			    run cp "$f" "$stage/usr/include/bsm/" ||
			    die "cannot stage bsm/${f##*/}"
		done
	fi
	# FreeBSD's UFS headers (include/Makefile installs sys/ufs/ffs
	# and sys/ufs/ufs), for libufs and the UFS tools; tools/build
	# stages three of them.
	for f in "$src"/sys/ufs/ffs/*.h "$src"/sys/ufs/ufs/*.h \
	    "$src"/sys/sys/gsb_crc32.h "$src"/sys/sys/_lock.h \
	    "$src"/sys/sys/_sx.h; do
		d=${f%/*}
		d=${d#"$src"/sys/}
		[ -f "$stage/usr/include/$d/${f##*/}" ] && continue
		run mkdir -p "$stage/usr/include/$d" &&
		    run cp "$f" "$stage/usr/include/$d/" ||
		    die "cannot stage $d/${f##*/}"
	done
	note "stage: feature tests"
	run sh "$top/compat/configure.sh" "${CC:-cc}" "$stage/usr/include/mkfb_config.h" ||
	    die "feature tests failed"
	# FreeBSD's <fstab.h> and <ttyent.h> where the C library has
	# none (musl); libmkfb then builds FreeBSD's fstab.c and
	# getttyent.c (compat/mkfb_fstab.c, compat/mkfb_ttyent.c).
	for h in fstab:FSTAB_H ttyent:TTYENT_H; do
		grep -q "^#define MKFB_HAVE_${h#*:} " \
		    "$stage/usr/include/mkfb_config.h" && continue
		run cp "$src/include/${h%:*}.h" "$stage/usr/include/" ||
		    die "cannot stage ${h%:*}.h"
	done
	# Build options that follow from the feature tests: FreeBSD's own
	# options for a system without the component.
	{
		echo "# Written by build.sh from the feature tests."
		grep -q '^#define MKFB_HAVE_OPENSSL ' \
		    "$stage/usr/include/mkfb_config.h" ||
		    echo "WITHOUT_OPENSSL="
		grep -q '^#define MKFB_HAVE_PAM ' \
		    "$stage/usr/include/mkfb_config.h" ||
		    echo "WITHOUT_PAM="
		# A glob(3) without GLOB_ALTDIRFUNC (musl): restore's
		# interactive mode needs it.
		grep -q '^#define MKFB_HAVE_GLOB_ALTDIRFUNC ' \
		    "$stage/usr/include/mkfb_config.h" ||
		    echo "WITHOUT_MKFB_GLOB_ALTDIRFUNC="
		# The host's own libbsm (macOS): FreeBSD's is not built.
		! grep -q '^#define MKFB_HAVE_LIBBSM ' \
		    "$stage/usr/include/mkfb_config.h" ||
		    echo "WITHOUT_MKFB_LIBBSM="
	} > "$stage/src.conf.host"
	# FreeBSD's libedit, libbz2, liblzma and libzstd where the host
	# has none (Fedora without libedit-devel, bzip2-devel or
	# xz-devel; macOS lacks liblzma and libzstd): static, into the
	# stage, like FreeBSD's other libraries; op_tools builds them
	# once the build tools exist.
	need_libs=
	for l in edit:LIBEDIT bz2:LIBBZ2 lzma:LIBLZMA zstd:LIBZSTD; do
		if ! grep -q "^#define MKFB_HAVE_${l#*:} " \
		    "$stage/usr/include/mkfb_config.h" &&
		    [ ! -f "$stage/usr/lib/lib${l%:*}.a" ] &&
		    [ ! -f "$stage/usr/lib/libprivate${l%:*}.a" ]; then
			need_libs="$need_libs lib${l%:*}"
		fi
	done
	# FreeBSD's libcrypt on OpenBSD, whose crypt(3) has bcrypt only:
	# FreeBSD's programs get DES and the other formats FreeBSD has.
	if [ "$tos" = OpenBSD ] && [ ! -f "$stage/usr/lib/libcrypt.a" ]; then
		need_libs="$need_libs libcrypt"
	fi
	note "stage: the compatibility library (libmkfb)"
	# compat/ is outside the FreeBSD tree, so FreeBSD's share/mk does
	# not give it an object directory of its own; name one.
	run mkdir -p "$makeobj/compat"
	(cd "$top/compat" &&
	    run env MAKEOBJDIR="$makeobj/compat" "$wrapper" -j "$jobs" MK_MAN=no all &&
	    run env MAKEOBJDIR="$makeobj/compat" "$wrapper" MK_MAN=no \
	    DESTDIR="$stage" install) ||
	    die "compat: build failed"
}

# apply_patches dir: put the patched copies of dir's files from
# patches/dir/*.patch into dir's object directory, where bmake finds a
# source before the one in the FreeBSD tree.  The FreeBSD tree itself
# is never changed.  A copy is made again when the patch or the
# original is newer.
#
# In a patched file, @MKFB_ROOT@ is replaced with the install root
# (empty for /): the paths of FreeBSD's own files in a script or in a
# program's pathnames.h point below it.  A source that names a header
# in quotes reads the header from its own directory first, so when a
# header is patched the directory's other C sources and headers are
# copied unchanged into the object directory as well.  (A patched C
# source finds the directory's headers through -I${.CURDIR},
# mk/mkfb.post.mk.)
# patch_source dir file: the FreeBSD file that patches/dir/file.patch
# changes: dir's own, or one that dir's Makefile reaches through
# .PATH (usr.bin/tftp builds libexec/tftpd's sources).
patch_source()
{
	local d="$1" f="$2" p
	if [ -f "$src/$d/$f" ]; then
		echo "$src/$d/$f"
		return 0
	fi
	for p in $("$wrapper" -C "$src/$d" -V '${.PATH}' 2>/dev/null); do
		case $p in
		/*)	;;
		*)	continue ;;
		esac
		[ -f "$p/$f" ] || continue
		echo "$p/$f"
		return 0
	done
	echo "$src/$d/$f"
}

apply_patches()
{
	local d="$1" p f obj orig rp hdr= hdirs= s
	[ -d "$top/patches/$d" ] || return 0
	# A directory that builds its subdirectories (usr.sbin/cron,
	# usr.sbin/lpr) has their patches in patches/dir/subdir.
	for s in "$top/patches/$d"/*/; do
		[ -d "$s" ] && [ -d "$src/$d/$(basename "$s")" ] || continue
		apply_patches "$d/$(basename "$s")" || return 1
	done
	obj=$("$wrapper" -C "$src/$d" -V '${.OBJDIR}') || return 1
	run mkdir -p "$obj"
	rp=$(printf '%s' "${root%/}" | sed 's/[\\|&]/\\&/g')
	for p in "$top/patches/$d"/*.patch; do
		[ -f "$p" ] || continue
		f=$(basename "$p" .patch)
		orig=$(patch_source "$d" "$f")
		case $f in
		*.h)	hdr=1
			# A header from a source directory on .PATH
			# (crypto/openssh/config.h): that directory's
			# files are copied too, so that its sources
			# include the patched copy.
			[ "${orig%/*}" = "$src/$d" ] ||
			    hdirs="$hdirs ${orig%/*}" ;;
		esac
		if [ -f "$obj/$f" ] && [ ! "$p" -nt "$obj/$f" ] &&
		    [ ! "$orig" -nt "$obj/$f" ]; then
			continue
		fi
		{ run patch -s -f -o "$obj/$f.new" "$orig" < "$p" &&
		    run sed "s|@MKFB_ROOT@|$rp|g" "$obj/$f.new" > "$obj/$f.sub" &&
		    run mv -f "$obj/$f.sub" "$obj/$f"; } ||
		    { rm -f "$obj/$f.new" "$obj/$f.sub"
		    die "patch $p does not apply"; }
		rm -f "$obj/$f.new"
		# The copy keeps the original's mode (a script).
		[ ! -x "$orig" ] || chmod +x "$obj/$f"
	done
	[ -n "$hdr" ] || return 0
	for f in "$src/$d"/*.c "$src/$d"/*.h; do
		[ -f "$f" ] || continue
		[ -f "$top/patches/$d/${f##*/}.patch" ] && continue
		[ -f "$obj/${f##*/}" ] && [ ! "$f" -nt "$obj/${f##*/}" ] &&
		    continue
		run cp -p "$f" "$obj/${f##*/}" ||
		    die "cannot copy $f into $obj"
	done
	for s in $hdirs; do
		for f in "$s"/*.c "$s"/*.h; do
			[ -f "$f" ] || continue
			[ -f "$top/patches/$d/${f##*/}.patch" ] && continue
			[ -f "$obj/${f##*/}" ] &&
			    [ ! "$f" -nt "$obj/${f##*/}" ] && continue
			run cp -p "$f" "$obj/${f##*/}" ||
			    die "cannot copy $f into $obj"
		done
	done
}

# check-patches: check that every patch applies to the FreeBSD tree.
op_check_patches()
{
	local p rel d f tmp n=0 bad=0
	tmp=$objdir/check-patches
	run mkdir -p "$tmp"
	for p in $(cd "$top/patches" && find . -name '*.patch' | sort); do
		rel=${p#./}
		d=$(dirname "$rel")
		f=$(basename "$rel" .patch)
		n=$((n + 1))
		if patch -s -f -o "$tmp/out" "$(patch_source "$d" "$f")" \
		    < "$top/patches/$rel" \
		    > "$tmp/log" 2>&1; then
			echo "ok $d/$f"
		else
			echo "FAILED $d/$f"
			cat "$tmp/log"
			bad=$((bad + 1))
		fi
		rm -f "$tmp/out" "$tmp/out.orig" "$tmp/out.rej"
	done
	note "$n patches, $bad that do not apply"
	[ "$bad" -eq 0 ]
}

# group name: print the group's directories, one per line.
# group_dirs group: the group's directories.  A second word on a line
# names a FreeBSD build option (OPENSSL, PAM) that the directory needs;
# on a host whose feature tests turn the option off (WITHOUT_OPENSSL in
# the stage's src.conf.host), the directory is left out, as FreeBSD's
# own build leaves it out without the option.
group_dirs()
{
	local f="$top/groups/$1" d opt
	[ -f "$f" ] || die "unknown group: $1 (see list-groups)"
	sed -e 's/#.*//' -e 's/[[:space:]]*$//' -e '/^$/d' "$f" |
	while read -r d opt; do
		if [ -n "$opt" ] &&
		    grep -q "^WITHOUT_$opt=" "$stage/src.conf.host" 2>/dev/null
		then
			continue
		fi
		echo "$d"
	done
}

# static_libs group: the group's libraries that are staged, not
# installed (all but the shared ones, MKFB_SHARED_LIBS).
static_libs()
{
	local d
	for d in $(group_dirs "$1"); do
		case $d in
		lib/*|secure/lib/*)	case " $shared_libs " in
			*" $d "*) ;;
			*)	echo "$d" ;;
			esac ;;
		esac
	done
}

# build group: stage the group's static libraries, then build its
# other directories in parallel, each with its log in the object
# directory, and write "ok dir" or "FAILED dir" to the results file.
# Fails when a directory did not build.
op_build()
{
	local g="$1" d libs progs logdir
	op_tools
	logdir=$objdir/logs/$g
	run mkdir -p "$logdir"
	# Static libraries (lib/ and secure/lib/) go to the stage first;
	# the shared ones are built and installed with the programs.
	libs= progs=
	for d in $(group_dirs "$g"); do
		case $d in
		lib/*|secure/lib/*)	case " $shared_libs " in
			*" $d "*)	progs="$progs $d" ;;
			*)		libs="$libs $d" ;;
			esac ;;
		*)	progs="$progs $d" ;;
		esac
	done
	progs=$(printf '%s\n' $progs)
	for d in $libs; do
		note "stage: $d"
		[ -n "$dryrun" ] || apply_patches "$d"
		# In a subshell: mk's own message on failure goes to the
		# log with the rest.
		(cross_helpers "$d" && mk "$d" -j "$jobs" MK_MAN=no all &&
		    mk "$d" MK_MAN=no DESTDIR="$stage" install) \
		    > "$logdir/$(echo "$d" | tr / _).log" 2>&1 ||
		    die "$d failed; see $logdir"
	done
	note "building $(echo "$progs" | wc -l | tr -d ' ') directories of group $g"
	[ -n "$dryrun" ] && return 0
	for d in $progs; do
		apply_patches "$d"
		cross_helpers "$d" >> "$logdir/$(echo "$d" | tr / _).log" 2>&1 ||
		    true
	done
	rm -f "$logdir/results"
	echo "$progs" | MKFB_WRAPPER=$wrapper MKFB_SRC=$src MKFB_LOGDIR=$logdir \
	    xargs -n 1 -P "$jobs" sh -c '
		d=$1; log=$MKFB_LOGDIR/$(echo "$d" | tr / _).log
		if (cd "$MKFB_SRC/$d" && "$MKFB_WRAPPER" -j1 all) > "$log" 2>&1
		then echo "ok $d"; else echo "FAILED $d"; fi >> "$MKFB_LOGDIR/results"
	    ' sh
	# A directory that needs another's program (fortune's datfiles
	# run strfile) may have been built before it: the directories that
	# failed are built once more, one at a time, in the group's order.
	if grep -q '^FAILED' "$logdir/results"; then
		for d in $progs; do
			grep -qx "FAILED $d" "$logdir/results" || continue
			if (cd "$src/$d" && "$wrapper" -j1 all) \
			    >> "$logdir/$(echo "$d" | tr / _).log" 2>&1; then
				grep -vx "FAILED $d" "$logdir/results" \
				    > "$logdir/results.new"
				echo "ok $d" >> "$logdir/results.new"
				mv "$logdir/results.new" "$logdir/results"
			fi
		done
	fi
	sort -k 2 "$logdir/results" > "$logdir/results.sorted"
	mv "$logdir/results.sorted" "$logdir/results"
	note "$(grep -c '^ok' "$logdir/results") built," \
	    "$(grep -c '^FAILED' "$logdir/results") failed; see $logdir/results"
	! grep -q '^FAILED' "$logdir/results"
}

op_install()
{
	local g="$1" d dest results
	dest=$destdir$root
	[ "$root" != / ] || [ -n "$destdir" ] || [ "$(id -u)" = 0 ] ||
	    die "installing to / needs root"
	[ -z "$metalog" ] || run mkdir -p "$dest"
	note "installing group $g below $dest"
	write_wrapper
	mtree_dirs BSD.root.dist "$dest"
	mtree_dirs BSD.usr.dist "$dest/usr"
	mtree_dirs BSD.var.dist "$dest/var"
	results=$objdir/logs/$g/results
	[ -f "$results" ] || die "group $g is not built (build.sh build=$g)"
	if grep -q '^FAILED' "$results"; then
		note "not installed, not built:" \
		    $(sed -n 's/^FAILED //p' "$results")
	fi
	# The notices file, with the programs (roadmap step 18).
	op_notices "$g"
	run mkdir -p "$dest/usr/share/doc/mkfreebase/$g"
	if [ -n "$metalog" ]; then
		run "$tooldir/bin/install" -U -M "$dest/METALOG" -D "$dest" \
		    -m 444 "$objdir/logs/$g/NOTICES" \
		    "$dest/usr/share/doc/mkfreebase/$g/NOTICES"
	else
		run "$tooldir/bin/install" -m 444 "$objdir/logs/$g/NOTICES" \
		    "$dest/usr/share/doc/mkfreebase/$g/NOTICES"
	fi
	for d in $(sed -n 's/^ok //p' "$results"); do
		# shellcheck disable=SC2086
		if [ -n "$metalog" ]; then
			# FreeBSD's NO_ROOT: install -U changes no owner and
			# records FreeBSD's in the METALOG, so the owners
			# must be FreeBSD's here, not the user's
			# (INSTALL_AS_USER, mk/src.conf).
			mk "$d" DESTDIR="$dest" -DNO_ROOT METALOG="$dest/METALOG" \
			    MK_INSTALL_AS_USER=no \
			    INSTALL="$tooldir/bin/install -U -M $dest/METALOG -D $dest" \
			    install installconfig > /dev/null
		else
			mk "$d" DESTDIR="$dest" install > /dev/null
		fi
	done
	# The data files (FILES) of the static libraries, such as
	# libmagic's magic database, which the programs read; the
	# libraries themselves are linked into the programs.
	for d in $(static_libs "$g"); do
		if [ -n "$metalog" ]; then
			mk "$d" DESTDIR="$dest" -DNO_ROOT METALOG="$dest/METALOG" \
			    MK_INSTALL_AS_USER=no \
			    INSTALL="$tooldir/bin/install -U -M $dest/METALOG -D $dest" \
			    installfiles installconfig > /dev/null
		else
			mk "$d" DESTDIR="$dest" installfiles > /dev/null
		fi
	done
	[ -n "$metalog" ] || install_configs "$g" "$dest" "$results"
	script_shells "$dest"
}

# script_shells dest: below an install root other than /, FreeBSD's
# scripts that start with #!/bin/sh run with the root's FreeBSD sh
# (from the coreutils group), as they do with /bin/sh on FreeBSD;
# the host's /bin/sh is another shell.  Nothing changes until the
# root has bin/sh, and a script that names another interpreter is
# left alone.
script_shells()
{
	local dest="$1" f l sh
	[ "$root" != / ] && [ -x "$dest/bin/sh" ] || return 0
	[ -z "$dryrun" ] || return 0
	sh=${root%/}/bin/sh
	find "$dest" -type f -perm -u+x ! -name '*.core' | while IFS= read -r f; do
		IFS= read -r l < "$f" 2>/dev/null || continue
		case $l in
		'#!/bin/sh'|'#!/bin/sh '*|'#! /bin/sh'|'#! /bin/sh '*) ;;
		*)	continue ;;
		esac
		if [ -w "$f" ]; then
			sed "1s|^#! */bin/sh|#!$sh|" "$f" > "$f.mkfb" &&
			    cat "$f.mkfb" > "$f"
		else
			chmod u+w "$f" &&
			    sed "1s|^#! */bin/sh|#!$sh|" "$f" > "$f.mkfb" &&
			    cat "$f.mkfb" > "$f" && chmod u-w "$f"
		fi
		rm -f "$f.mkfb"
	done
}

# install_configs group dest results: the configuration files of the
# group's programs (CONFS, such as etc/locate.rc), which FreeBSD
# installs with installconfig ("make distribution") and not with
# install.  As on a new FreeBSD system a missing file is installed;
# a file that exists, perhaps changed by its user, is kept.  With -U
# (a staging directory for packagers) op_install installs them all.
install_configs()
{
	local g="$1" dest="$2" results="$3" cstage d f
	cstage=$objdir/confstage/$g
	run rm -rf "$cstage"
	# The directories of FreeBSD's "make distribution", which some
	# installconfig targets write into (var/db/services.db).
	mtree_dirs BSD.root.dist "$cstage"
	mtree_dirs BSD.var.dist "$cstage/var"
	for d in $(sed -n 's/^ok //p' "$results") $(static_libs "$g"); do
		mk "$d" DESTDIR="$cstage" installconfig > /dev/null
	done
	[ -n "$dryrun" ] && return 0
	(cd "$cstage" && find . ! -type d) | while IFS= read -r f; do
		f=${f#./}
		if [ -e "$dest/$f" ] || [ -L "$dest/$f" ]; then
			note "kept $dest/$f"
			continue
		fi
		mkdir -p "$(dirname "$dest/$f")" &&
		    cp -pP "$cstage/$f" "$dest/$f" ||
		    die "cannot install $dest/$f"
	done
}

# tests: build FreeBSD's ATF (the libraries into the stage, atf-sh and
# atf-check into the test root) and the group's tests, and install the
# tests below the test root, $objdir/testroot/usr/tests, as FreeBSD
# installs them below /usr/tests.  Only programs that built are
# considered.
op_tests()
{
	local g="$1" d testroot logdir results log perl
	op_tools
	# The interpreter of FreeBSD's Perl tests (pax's): FreeBSD's
	# share/mk names the ports' /usr/local/bin/perl; the host's.
	perl=
	[ -x /usr/bin/perl ] && perl=/usr/bin/perl
	testroot=$objdir/testroot
	logdir=$objdir/logs/$g
	results=$logdir/results
	[ -f "$results" ] || die "group $g is not built (build.sh build=$g)"
	if [ ! -f "$stage/usr/lib/libprivateatf-c++.a" ] ||
	    [ ! -x "$testroot/usr/libexec/atf-sh" ]; then
		note "tests: FreeBSD's ATF"
		mtree_dirs BSD.usr.dist "$testroot/usr"
		for d in lib/atf/libatf-c lib/atf/libatf-c++; do
			mk "$d" -j "$jobs" MK_MAN=no all
			mk "$d" MK_MAN=no DESTDIR="$stage" install
		done
		for d in libexec/atf/atf-check libexec/atf/atf-sh; do
			mk "$d" -j "$jobs" MK_MAN=no all
			mk "$d" MK_MAN=no DESTDIR="$testroot" install
		done
	fi
	mtree_dirs BSD.tests.dist "$testroot/usr/tests"
	# FreeBSD's programs that the tests call (sh, find, grep and the
	# rest of groups/testtools), below the test root only.
	# The build is incremental: it costs little when they are built,
	# and it rebuilds them after check_inputs has removed the objects.
	if [ "$g" != testtools ]; then
		op_build testtools ||
		    note "tests: some of the test tools did not build"
		mtree_dirs BSD.root.dist "$testroot"
		for d in $(sed -n 's/^ok //p' \
		    "$objdir/logs/testtools/results"); do
			(mk "$d" MK_MAN=no DESTDIR="$testroot" install) \
			    > /dev/null 2>&1 ||
			    note "tests: $d did not install"
		done
	fi
	# Files the tests of a whole tree share (usr.bin's regress.m4).
	for d in bin/tests usr.bin/tests; do
		(cd "$src/$d" && "$wrapper" MKFB_TESTS=yes MK_MAN=no \
		    DESTDIR="$testroot" install) > /dev/null 2>&1 ||
		    note "tests: $d did not install"
	done
	# Empty when none of the group's directories has FreeBSD tests.
	: > "$logdir/tests-results"
	for d in $(sed -n 's/^ok //p' "$results"); do
		[ -d "$src/$d/tests" ] || continue
		# tests/NOTBUILT gives the reason for each.
		grep -qx "$d" "$top/tests/NOTBUILT" && continue
		log=$logdir/tests_$(echo "$d" | tr / _).log
		if (cd "$src/$d/tests" &&
		    "$wrapper" -j "$jobs" MKFB_TESTS=yes MK_MAN=no \
		    ${perl:+TAP_PERL_INTERPRETER="$perl"} all &&
		    "$wrapper" MKFB_TESTS=yes MK_MAN=no DESTDIR="$testroot" \
		    ${perl:+TAP_PERL_INTERPRETER="$perl"} install) \
		    > "$log" 2>&1; then
			echo "ok $d"
		else
			echo "FAILED $d"
		fi >> "$logdir/tests-results"
	done
	note "tests: $(grep -c '^ok' "$logdir/tests-results") built," \
	    "$(grep -c '^FAILED' "$logdir/tests-results") failed;" \
	    "see $logdir/tests-results"
	! grep -q '^FAILED' "$logdir/tests-results"
}

# test: run the group's tests against the programs in the install
# root: FreeBSD's tests with scripts/tests.sh, then the project's
# tests of FreeBSD's behaviour, recorded on FreeBSD (tests/<dir>),
# with scripts/compare.sh, into the same results file.  Fails when a
# test case failed.
op_test()
{
	local g="$1" testroot logdir d golden rv=0
	if [ -n "$cross" ]; then
		echo "build.sh: the tests of a cross build run on $target" >&2
		return 1
	fi
	testroot=$objdir/testroot
	logdir=$objdir/logs/$g
	[ -f "$logdir/tests-results" ] ||
	    die "tests of group $g are not built (build.sh tests=$g)"
	rm -rf "$logdir/test-failures"
	# The tests of the other groups call FreeBSD's coreutils (stat,
	# wc, tr and others) and expect their output.
	if [ "$g" != coreutils ] && [ ! -x "$destdir$root/usr/bin/stat" ]
	then
		note "warning: the coreutils group is not installed below" \
		    "$destdir$root; tests will call the host's programs"
	fi
	if grep -q '^ok ' "$logdir/tests-results"; then
		sh "$top/scripts/tests.sh" -T "$testroot" \
		    -R "$destdir$root" -o "$logdir/test-results.tsv" \
		    -L "$logdir/test-failures" \
		    $(sed -n 's/^ok //p' "$logdir/tests-results") || rv=1
	else
		note "tests: none of FreeBSD's for group $g"
		: > "$logdir/test-results.tsv"
	fi
	golden=
	for d in $(sed -n 's/^ok //p' "$logdir/results"); do
		[ -d "$top/tests/$d" ] && golden="$golden $d"
	done
	[ -n "$golden" ] || return "$rv"
	# shellcheck disable=SC2086
	sh "$top/scripts/compare.sh" -T "$testroot" -R "$destdir$root" \
	    -o "$logdir/test-results.tsv" -L "$logdir/test-failures" \
	    $golden || rv=1
	note "$(awk -F '\t' '$2 != "golden" { next }
	    $4 == "skipped" { k++; next }
	    { t++; if ($4 == "passed") p++ }
	    END { printf "%d of %d cases recorded on FreeBSD passed", p, t
		if (k) printf ", %d skipped", k }' \
	    "$logdir/test-results.tsv")"
	return "$rv"
}

# notices g: write the notices file of group g from what this build
# compiled (scripts/notices.sh) to $objdir/logs/<g>/NOTICES.  The
# libraries build.sh stages for its tools are included: listing a
# notice a program does not need is harmless, missing one is not.
op_notices()
{
	local g="$1" d dirs
	[ -f "$objdir/logs/$g/results" ] ||
	    die "group $g is not built (build.sh build=$g)"
	# With FreeBSD's libraries that are staged where the host has
	# none (stage_compat): the programs are linked with them.
	# A directory that was not built has no object directory, and
	# none is made for it here (MK_AUTO_OBJ): notices.sh then finds
	# no dependency files.
	dirs="$makeobj/compat"
	for d in tools/build lib/libmd lib/libnetbsd lib/libedit lib/libbz2 \
	    lib/liblzma lib/libzstd lib/libcrypt $(group_dirs "$g"); do
		dirs="$dirs $("$wrapper" -C "$src/$d" MK_AUTO_OBJ=no \
		    -V .OBJDIR)"
	done
	# shellcheck disable=SC2086
	MKFB_MAKEOBJ=$makeobj sh "$top/scripts/notices.sh" "$top" "$src" \
	    "mkfreebase-$g $(release_version)" $dirs \
	    > "$objdir/logs/$g/NOTICES" ||
	    die "notices of group $g failed"
}

# release_version: the version of a release from these sources:
# FreeBSD's version with its patch level and without a hyphen (15.2,
# 15.2p1), and mkfreebase's revision suffix from release/REVISION when
# it is above 0 (15.2_1).  notes/decisions.md, "Install layout and
# versioning", point 7.
release_version()
{
	local rev branch v r
	rev=$(sed -n 's/^REVISION="\(.*\)"/\1/p' "$src/sys/conf/newvers.sh")
	branch=$(sed -n 's/^BRANCH="\(.*\)"/\1/p' "$src/sys/conf/newvers.sh")
	case $branch in
	RELEASE)	v=$rev ;;
	RELEASE-p*)	v=$rev${branch#RELEASE-} ;;
	*)		v=$rev.$(echo "$branch" | tr -d -- -) ;;
	esac
	r=$(sed -e 's/#.*//' -e '/^[[:space:]]*$/d' \
	    "$top/release/REVISION" 2>/dev/null || true)
	[ -n "$r" ] && [ "$r" != 0 ] && v=${v}_$r
	echo "$v"
}

# manifest: list the FreeBSD sources that the build of group g, its
# tests and the build tools read (scripts/release-files.sh), and merge
# them into release/<g>.files, the manifest of the release.  Run it on
# each target host; the manifest is the union.
op_manifest()
{
	local g="$1" d dirs m
	[ -f "$objdir/logs/$g/tests-results" ] ||
	    die "group $g and its tests are not built (build.sh build=$g tests=$g)"
	dirs="tools/build lib/libmd usr.bin/xinstall lib/libnetbsd"
	dirs="$dirs usr.sbin/nmtree usr.bin/yacc"
	dirs="$dirs lib/libopenbsd tools/build/bootstrap-m4 usr.bin/m4"
	dirs="$dirs usr.bin/lex bin/sh"
	for d in $build_tools; do
		dirs="$dirs $d"
	done
	dirs="$dirs lib/libedit lib/libbz2 lib/liblzma lib/libzstd"
	dirs="$dirs lib/libcrypt"
	dirs="$dirs lib/atf/libatf-c lib/atf/libatf-c++"
	dirs="$dirs libexec/atf/atf-check libexec/atf/atf-sh bin/tests"
	dirs="$dirs usr.bin/tests"
	dirs="$dirs $(group_dirs "$g") $(group_dirs testtools)"
	m=$top/release/$g.files
	run mkdir -p "$top/release"
	sh "$top/scripts/release-files.sh" "$src" "$makeobj" "$wrapper" \
	    $dirs > "$objdir/manifest.read" ||
	    die "cannot list the sources that group $g read"
	{
		[ -f "$m" ] && sed -e '/^#/d' "$m"
		cat "$objdir/manifest.read"
	} | LC_ALL=C sort -u > "$objdir/manifest.new"
	{
		echo "# The FreeBSD sources in a release of group $g, made by"
		echo "# build.sh manifest=$g on each target host.  dir/ is a"
		echo "# whole tree, dir/* the files directly in dir."
		cat "$objdir/manifest.new"
	} > "$m"
	note "manifest: $(grep -vc '^#' "$m") entries in $m"
}

op_show_params()
{
	cat <<PARAMS
source tree:     $top
FreeBSD sources: $src ($(sed -n 's/^REVISION="\(.*\)"/\1/p' "$src/sys/conf/newvers.sh")-$(sed -n 's/^BRANCH="\(.*\)"/\1/p' "$src/sys/conf/newvers.sh"))
host:            $host ($halias)
target:          $target ($talias), MACHINE=$machine MACHINE_ARCH=$machine_arch
object dir:      $objdir
stage:           $stage
install root:    $root
destdir:         ${destdir:-(none)}
METALOG:         ${metalog:+yes}${metalog:-no}
jobs:            $jobs
bmake wrapper:   $wrapper
PARAMS
}

# Every operation runs, also after one that failed (a group installs
# and is tested without the directories that did not build); the exit
# status says whether all of them succeeded.
# The default group: in a release tarball, which holds its own group
# and testtools, that group; in a checkout with several, coreutils.
defgroup=
for f in "$top"/groups/*; do
	case ${f##*/} in testtools) continue ;; esac
	if [ -z "$defgroup" ]; then
		defgroup=${f##*/}
	else
		defgroup=coreutils
		break
	fi
done

status=0
for op in "$@"; do
	case $op in
	*=*)	arg=${op#*=}; op=${op%%=*} ;;
	*)	arg=$defgroup ;;
	esac
	case $op in
	tools)		op_tools ;;
	stage)		op_tools ;;
	build)		op_build "$arg" ;;
	install)	op_install "$arg" ;;
	tests)		op_tests "$arg" ;;
	test)		op_test "$arg" ;;
	manifest)	op_manifest "$arg" ;;
	notices)	op_notices "$arg" ;;
	version)	release_version ;;
	makewrapper)	bootstrap_bmake; write_wrapper; echo "$wrapper" ;;
	check-patches)	op_check_patches ;;
	bmake-tests)	bootstrap_bmake
			(cd "$tooldir/bmake-build" &&
			    sh "$src/contrib/bmake/boot-strap" op=test \
			    $(cut -d' ' -f2- "$tooldir/.bmake-config")) ;;
	show-params)	op_show_params ;;
	list-targets)	targets | awk -F '\t' '{ printf "%-22s %s\n", $1, $2 }' ;;
	list-groups)	ls "$top/groups" ;;
	*)		die "unknown operation: $op (see -h)" ;;
	esac || status=1
done
exit "$status"
