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
# notices.sh: write the notices file of a group: the license texts and
# acknowledgements that the sources compiled into its programs and
# libraries require (notes/decisions.md, "Licenses with an advertising
# clause are accepted").  build.sh runs it (build.sh notices=group)
# after the group is built; the file goes into the release and is
# installed with the programs.
#
# The sources are those in the compiler's dependency files (.depend.*)
# of the group's directories and of the directories below them (the
# programs of usr.sbin/lpr and usr.sbin/cron), of the compatibility
# library and of FreeBSD's libegacy, without the tests.  For each source file the
# first comment that holds a copyright notice is its notice; equal
# notices are printed once, followed by the files they cover.
#
# Usage: notices.sh top src title objdir ...

set -eu

top=$1 src=$2 title=$3
shift 3

tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/mkfb-notices.XXXXXX")
trap 'rm -rf "$tmpdir"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
tmp=$tmpdir/n

# The source files, relative to the project's top directory.  A
# patched FreeBSD file is compiled from its copy in the object
# directory (MKFB_MAKEOBJ, build.sh's MAKEOBJDIRPREFIX), which is
# <prefix><src>/<MACHINE>.<MACHINE_ARCH>/<dir> for FreeBSD's <dir>.
# The compiler runs there, so the dependency file names the copy
# without a directory ("cat.c"), or with the object directory's: both
# are listed as the FreeBSD file of that name in <dir>, whose notice
# the patch keeps.  Other files of an object directory are generated
# and have no notice of their own.
mo=${MKFB_MAKEOBJ:-/nonexistent}
for o in "$@"; do
	[ -d "$o" ] || continue
	find "$o" -name tests -prune -o -type d -print
done | sort -u | while read -r o; do
	case $o in
	"$mo$src"/*/*)	d=${o#"$mo$src"/}; d=$src/${d#*/}/ ;;
	*)		d= ;;
	esac
	find "$o" -maxdepth 1 -name '.depend.*' -type f -exec cat {} + |
	    tr ' \t\\:' '\n\n\n\n' |
	    awk -v d="$d" '/^\// { print; next }
		d != "" && /^[^\/]/ { print d $0 }'
done |
    sed -e "s|^$mo$src/[^/]*/|$src/|" |
    sed -n -e "s|^$top/||p" | grep -v '^obj/' |
    awk '{
	n = split($0, c, "/"); k = 0
	for (i = 1; i <= n; i++) {
		if (c[i] == "" || c[i] == ".")
			continue
		if (c[i] == ".." && k > 0) { k--; continue }
		p[++k] = c[i]
	}
	out = ""
	for (i = 1; i <= k; i++)
		out = out (i > 1 ? "/" : "") p[i]
	print out
    }' | sort -u |
    # A name of an object directory that is no file in FreeBSD's
    # directory is a patched copy of a file that the directory reaches
    # through .PATH, whose patch names it ("--- a/<path>"), or an
    # object or a generated source, which has no original.
    while read -r f; do
	if [ -f "$top/$f" ]; then
		printf '%s\n' "$f"
		continue
	fi
	p=$top/patches/${f#"${src#"$top"/}"/}.patch
	[ -f "$p" ] || continue
	o=$(sed -n 's|^--- a/||p' "$p" | head -n 1)
	[ -z "$o" ] || printf '%s/%s\n' "${src#"$top"/}" "$o"
    done | sort -u > "$tmp.files"

# For each file: "path<TAB>line" for every line of its notice.
while read -r f; do
	awk -v f="$f" '
		!inside && /\/\*/ { inside = 1; n = 0; has = 0 }
		inside {
			l = $0
			sub(/^[ \t]*\/\*-?[ \t]?/, "", l)
			sub(/[ \t]*\*\/.*$/, "", l)
			sub(/^[ \t]*\*\*?[ \t]?/, "", l)
			sub(/[ \t]+$/, "", l)
			# Version tags differ from file to file; they are
			# not part of the notice.
			if (l !~ /\$(FreeBSD|NetBSD|OpenBSD|Id)[:$]/ &&
			    l !~ /^@\(#\)/)
				lines[++n] = l
			if (l ~ /[Cc]opyright|SPDX-License-Identifier/)
				has = 1
			if ($0 ~ /\*\//) {
				inside = 0
				if (has) {
					while (n > 0 && lines[n] == "") n--
					s = 1
					while (s <= n && lines[s] == "") s++
					for (i = s; i <= n; i++)
						printf "%s\t%s\n", f, lines[i]
					exit
				}
			}
		}
	' "$top/$f"
done < "$tmp.files" > "$tmp.lines"

# Group the files by notice, and print each notice once with its files.
awk -F '\t' '
	$1 != cur { if (cur != "") done(); cur = $1; text = "" }
	{ text = text substr($0, length($1) + 2) "\n" }
	function done() {
		if (!(text in id)) { id[text] = ++nt; notice[nt] = text }
		files[id[text]] = files[id[text]] "  " cur "\n"
	}
	END {
		if (cur != "") done()
		for (i = 1; i <= nt; i++) {
			printf "\n%s\nFiles:\n%s", notice[i], files[i]
			printf "\n------------------------------------------------------------------------\n"
		}
	}
' "$tmp.lines" > "$tmp.notices"

# Files without a copyright notice of their own.
cut -f 1 "$tmp.lines" | sort -u > "$tmp.withnotice"
comm -23 "$tmp.files" "$tmp.withnotice" > "$tmp.without"

hr()
{
	echo "========================================================================"
}

{
	echo "$title: notices"
	echo
	echo "This file reproduces the copyright notices, license conditions"
	echo "and acknowledgements of the source code compiled into these"
	echo "programs, as their licenses require for redistribution in binary"
	echo "form."
	echo
	hr
	echo "Acknowledgements"
	hr
	echo
	echo "Licenses with an advertising clause require the following"
	echo "acknowledgements:"
	echo
	# The sentence after "must display the following acknowledgement".
	cut -f 2- "$tmp.lines" | awk '
		/^This product includes software developed/ { a = ""; on = 1 }
		on { a = a " " $0 }
		on && /\.$/ {
			gsub(/[ \t]+/, " ", a)
			sub(/^ /, "", a)
			print "  " a
			on = 0
		}
	' | sort -u
	echo
	hr
	echo "mkfreebase"
	hr
	echo
	cat "$top/LICENSE"
	echo
	hr
	echo "FreeBSD (COPYRIGHT)"
	hr
	echo
	cat "$src/COPYRIGHT"
	if [ -s "$tmp.without" ]; then
		echo
		echo "Source files with no copyright notice of their own (some"
		echo "say that they are in the public domain):"
		echo
		sed 's/^/  /' "$tmp.without"
	fi
	echo
	hr
	echo "Notices of the source files"
	hr
	cat "$tmp.notices"
	# The GPL's text, while GPL code is compiled in.
	if grep -q 'GNU General Public License' "$tmp.lines"; then
		echo
		hr
		echo "GNU General Public License"
		hr
		echo
		for f in $(grep 'GNU General Public License' "$tmp.lines" |
		    cut -f 1 | sort -u); do
			d=$(dirname "$top/$f")
			while [ "$d" != "$top" ] && [ ! -f "$d/COPYING" ]; do
				d=$(dirname "$d")
			done
			[ -f "$d/COPYING" ] && echo "$d/COPYING"
		done | sort -u | while read -r c; do
			cat "$c"
		done
	fi
}
