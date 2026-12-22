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
# release-files.sh: list the parts of the FreeBSD source tree that a
# build of one group read, for the manifest of a release
# (release/<group>.files).  build.sh runs it (build.sh manifest=group)
# after the group, its tests and the test tools are built.
#
# The records it reads:
# - the compiler's dependency files (.depend.*) in the object
#   directory, for every source file and header compiled;
# - the directories of .PATH in every directory built, since the
#   dependency files name a source found there without its directory;
# - bmake's dependency graph (-dg1), for a source that a rule copies
#   or generates from a file elsewhere;
# - the commands of a dry run against an empty object tree, with the
#   tests, for files named only in commands or in a test's TESTSRC;
# - bmake's .MAKE.MAKEFILES, for every Makefile and share/mk file
#   read, in every directory built;
# - "bmake -n install" of every directory built, for the headers it
#   copies into the stage and the other files it installs;
# - a short list of files that the build reads in other ways.
#
# For every file found, the whole directory holding it is listed, so
# that a header another host includes next to it is there as well.
# Each line of the output is one of:
#   dir/    the directory and everything below it;
#   dir/*   the files directly in the directory;
#   file    one file.
#
# Usage: release-files.sh src makeobj wrapper dir ...
# where the dirs are the FreeBSD directories that were built.

set -eu

src=$1 makeobj=$2 wrapper=$3
shift 3

tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/mkfb-files.XXXXXX")
trap 'rm -rf "$tmpdir"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
tmp=$tmpdir/f
: > "$tmp.files"

# Trees that the build uses whole: FreeBSD's make files, bmake's
# sources (build.sh bootstraps bmake from them), FreeBSD's support for
# building on other hosts and the mtree specifications.
{
	echo share/mk/
	echo contrib/bmake/
	echo tools/build/
	# The Casper services' headers, staged by build.sh.
	echo lib/libcasper/
	echo etc/mtree/
	# Read by build.sh, by compat/Makefile and by notices.sh, not
	# compiled.
	echo COPYRIGHT
	# FreeBSD's install(1) in sh, used until FreeBSD's own install(1)
	# is built.
	echo tools/install.sh
	echo sys/conf/newvers.sh
	# The user and group databases that build.sh's mtree reads
	# (mtree -N).
	echo etc/group
	echo etc/master.passwd
	echo sys/sys/errno.h
	echo lib/libc/gen/errlst.c
	# The directories built, with their tests.
	for d in "$@"; do
		echo "$d/"
		# A file that a Makefile reads with a command while it is
		# parsed ("!="), which none of the records below shows.
		case $d in
		lib/ncurses/*)	echo contrib/ncurses/dist.mk ;;
		esac
	done
} > "$tmp.fixed"

# belowsrc: print the paths below $src among the words read, relative
# to $src, without "//", "./" or "dir/.." in them.
belowsrc()
{
	tr ' \t\\:"' '\n\n\n\n\n' | awk '/^\// {
		n = split($0, c, "/"); k = 0
		for (i = 1; i <= n; i++) {
			if (c[i] == "" || c[i] == ".")
				continue
			if (c[i] == ".." && k > 0) {
				k--
				continue
			}
			p[++k] = c[i]
		}
		out = ""
		for (i = 1; i <= k; i++)
			out = out "/" p[i]
		print out
	}' | sed -n "s|^$src/||p"
}

# 1. Dependency files: of the compatibility library and of the
# directories given, with what is below them (their tests).  Not of
# the whole object tree, which can hold other groups.
{
	find "$makeobj/compat" -name '.depend.*' -type f -exec cat {} +
	for d in "$@"; do
		[ -d "$src/$d" ] || continue
		o=$(cd "$src/$d" && "$wrapper" -V .OBJDIR 2>/dev/null) || continue
		[ -d "$o" ] || continue
		find "$o" -name '.depend.*' -type f -exec cat {} +
	done
} | belowsrc >> "$tmp.files"

# Every directory with sources must have been compiled in this object
# tree, or the headers and sources it reads are missing from the list.
# FreeBSD's libedit and libbz2 are built only where the host has none.
missing=
for d in "$@"; do
	[ -d "$src/$d" ] || continue
	s=$(cd "$src/$d" && "$wrapper" -V SRCS 2>/dev/null) || s=
	[ -n "$s" ] || continue
	o=$(cd "$src/$d" && "$wrapper" -V .OBJDIR 2>/dev/null) || o=
	[ -n "$o" ] && ls "$o"/.depend.* > /dev/null 2>&1 && continue
	case $d in
	lib/libedit|lib/libbz2|lib/liblzma|lib/libzstd|lib/libcrypt)
		# Staged only where the host lacks the library; the
		# manifest of a release joins those of every host.
		echo "release-files.sh: $d: not built on this host" >&2 ;;
	*)	missing="$missing $d" ;;
	esac
done
if [ -n "$missing" ]; then
	echo "release-files.sh: not compiled in $makeobj:$missing" >&2
	echo "release-files.sh: run a full build first" >&2
	exit 1
fi

# 2. Makefiles read, and 3. headers installed into the stage.
# The dependency files name a source found through .PATH by its bare
# name, without its directory.  The manifest lists directories, so the
# directories of .PATH are listed (as a file in each, which the
# directory list below turns into dir/*).  compat/ is outside the
# FreeBSD tree and takes its sources from it the same way.
searchpath()
{
	(cd "$1" && "$wrapper" -V .PATH 2>/dev/null) |
	    tr ' ' '\n' | sed -n 's|^/.*[^/]$|&/.|p' | belowsrc
}
# A source that a rule copies or generates from a file elsewhere
# (tools/build's explicit_bzero.c on macOS) is in neither: bmake's
# dependency graph (-dg1) names every prerequisite with its path.
# Directories are named too; only files say what to keep.
filesonly()
{
	while read -r f; do
		[ -d "$src/$f" ] || echo "$f"
	done
}
graph()
{
	(cd "$1" && "$wrapper" -n -dg1 all 2>&1) | belowsrc | filesonly
}
# A file named only in a rule's commands (gh-bc copies its manual from
# contrib/bc/manuals/bc) or in a test's TESTSRC (contrib/netbsd-tests)
# shows in the commands of a dry run, which print nothing for what is
# already built: run it against an empty object tree, with a copy of
# the wrapper that points there, and with the tests.
sed "s|MAKEOBJDIRPREFIX='[^']*'|MAKEOBJDIRPREFIX='$tmp.obj'|" \
    "$wrapper" > "$tmp.wrap"
chmod +x "$tmp.wrap"
dryrun()
{
	(cd "$1" && "$tmp.wrap" -n MKFB_TESTS=yes DESTDIR="$tmp.dest" \
	    all install 2>/dev/null) | belowsrc | filesonly
}
for d in "$src/../../compat" $(printf "$src/%s " "$@"); do
	[ -d "$d" ] || continue
	searchpath "$d" | sed 's|$|/x|' >> "$tmp.files"
	graph "$d" >> "$tmp.files"
	dryrun "$d" >> "$tmp.files"
done
for d in "$@"; do
	[ -d "$src/$d" ] || continue
	(cd "$src/$d" && "$wrapper" -V .MAKE.MAKEFILES 2>/dev/null) |
	    belowsrc >> "$tmp.files" || true
	(cd "$src/$d" && "$wrapper" -n MKFB_TESTS=yes \
	    DESTDIR="$tmp.dest" install 2>/dev/null) |
	    belowsrc >> "$tmp.files" || true
done

# Whole directories for the files found, except those below a tree
# that is already listed whole.
sed 's|/[^/]*$||' "$tmp.files" | sort -u |
    while read -r dir; do
	[ -d "$src/$dir" ] && echo "$dir/*"
    done > "$tmp.dirs"
cat "$tmp.fixed" "$tmp.dirs" | sort -u |
    awk '
	/\/$/ { trees[++n] = $0 }
	{ lines[++m] = $0 }
	END {
		for (i = 1; i <= m; i++) {
			l = lines[i]; keep = 1
			for (j = 1; j <= n; j++)
				if (l != trees[j] &&
				    substr(l, 1, length(trees[j])) == trees[j]) {
					keep = 0; break
				}
			if (keep)
				print l
		}
	}'
