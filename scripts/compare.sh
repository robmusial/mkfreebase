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
# compare.sh: run the project's tests of FreeBSD's behaviour
# (tests/<dir>/<case>.sh) against the programs in an install root, and
# compare what each case writes and its exit status with what the same
# case did on FreeBSD (<case>.out, <case>.err, <case>.status, recorded
# by scripts/record-freebsd.sh).  These tests are for programs whose
# behaviour FreeBSD's own tests do not cover.
#
# A case is a sh script.  It runs, as on FreeBSD, in a directory of
# its own that holds a copy of the files of tests/<dir>/data and is
# also its HOME and TMPDIR, with standard input from /dev/null,
# TZ=UTC, no locale variables, and a PATH with the install root first,
# then the test root (FreeBSD's tools for the tests) and the host's
# directories.  The results are appended to the results file in the
# form scripts/tests.sh writes, with "golden" as the program:
#
#   directory <TAB> golden <TAB> case <TAB> result <TAB> reason
#
# Usage: compare.sh -T testroot -R installroot -o results [-L logdir]
#            [-t seconds] directory ...
#
# The exit status is 1 when a case failed or was broken, and 0
# otherwise.

set -u

top=$(cd "$(dirname "$0")/.." && pwd -P)
testroot=
root=
out=
limit=60
logdir=
while getopts "L:o:R:T:t:" opt; do
	case $opt in
	L)	logdir=$OPTARG ;;
	o)	out=$OPTARG ;;
	R)	root=$OPTARG ;;
	T)	testroot=$OPTARG ;;
	t)	limit=$OPTARG ;;
	*)	echo "usage: compare.sh -T testroot -R root -o results dir ..." >&2
		exit 2 ;;
	esac
done
shift $((OPTIND - 1))
[ -n "$testroot" ] && [ -n "$root" ] && [ -n "$out" ] || {
	echo "compare.sh: -T, -R and -o are required" >&2
	exit 2
}
# The cases run in their own work directories, so make the roots
# and the output files absolute.
abspath() {
	case $1 in
	/*)	printf '%s\n' "$1" ;;
	*)	printf '%s/%s\n' "$(pwd -P)" "$1" ;;
	esac
}
testroot=$(abspath "$testroot")
root=$(abspath "$root")
out=$(abspath "$out")
[ -z "$logdir" ] || logdir=$(abspath "$logdir")

tpath=$root/bin:$root/usr/bin:$root/sbin:$root/usr/sbin
tpath=$tpath:$testroot/bin:$testroot/usr/bin:$testroot/sbin
tpath=$tpath:$testroot/usr/sbin:/usr/bin:/bin:/usr/sbin:/sbin
# FreeBSD's sh, as /bin/sh on FreeBSD runs the cases there.
fsh=$testroot/bin/sh
[ -x "$fsh" ] || fsh=/bin/sh
tmo=$root/bin/timeout
[ -x "$tmo" ] || tmo=$root/usr/bin/timeout
# A group without coreutils uses the copy in the test root.
[ -x "$tmo" ] || tmo=$testroot/bin/timeout

if [ -z "${TMPDIR:-}" ] && [ -d /var/tmp ] && [ -w /var/tmp ]; then
	work=/var/tmp
else
	work=${TMPDIR:-/tmp}
fi
work=$(mktemp -d "$work/mkfb-compare.XXXXXX") || exit 1
scrub()
{
	chmod -R u+rwx "$1" 2>/dev/null
	rm -rf "$1"
}
trap 'scrub "$work"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

# A case that sets a locale the host does not have is skipped: the C
# library, not the program, decides what that locale means.  A host
# whose locale(1) lists nothing (musl's C library has no list, and
# treats every locale as UTF-8) runs the case.
locales=
if command -v locale > /dev/null 2>&1; then
	locales=$(locale -a 2>/dev/null | tr 'A-Z' 'a-z' | tr -d -- -)
fi
missing_locale()
{
	local l n

	[ -n "$locales" ] || return 1
	for l in $(sed -n 's/.*L[A-Z_]*=\([A-Za-z_]*\.[A-Za-z0-9-]*\).*/\1/p' \
	    "$1"); do
		n=$(echo "$l" | tr 'A-Z' 'a-z' | tr -d -- -)
		if ! echo "$locales" | grep -qx "$n"; then
			echo "$l"
			return 0
		fi
	done
	return 1
}

failed=0
for d in "$@"; do
	for c in "$top/tests/$d"/*.sh; do
		[ -f "$c" ] || continue
		name=$(basename "$c" .sh)
		exp=${c%.sh}
		if [ ! -f "$exp.status" ]; then
			printf '%s\tgolden\t%s\tbroken\tnot recorded on FreeBSD\n' \
			    "$d" "$name" >> "$out"
			failed=1
			continue
		fi
		if l=$(missing_locale "$c"); then
			printf '%s\tgolden\t%s\tskipped\tthe host has no %s locale\n' \
			    "$d" "$name" "$l" >> "$out"
			continue
		fi
		w=$work/run
		scrub "$w"
		mkdir -p "$w"
		[ ! -d "$top/tests/$d/data" ] || cp -R "$top/tests/$d/data/." "$w/"
		(cd "$w" && env -i HOME="$w" TMPDIR="$w" PATH="$tpath" TZ=UTC \
		    USER="$(id -un)" LOGNAME="$(id -un)" \
		    "$tmo" -s KILL "$limit" "$fsh" "$c" \
		    > "$work/.out" 2> "$work/.err" < /dev/null)
		echo $? > "$work/.status"
		reason=
		for k in out err status; do
			cmp -s "$exp.$k" "$work/.$k" ||
			    reason="$reason${reason:+, }$k differs"
		done
		if [ -z "$reason" ]; then
			printf '%s\tgolden\t%s\tpassed\t\n' "$d" "$name" >> "$out"
			continue
		fi
		printf '%s\tgolden\t%s\tfailed\t%s\n' "$d" "$name" "$reason" \
		    >> "$out"
		failed=1
		if [ -n "$logdir" ]; then
			k=$logdir/$(echo "$d" | tr / _)/golden.$name
			mkdir -p "$k"
			for x in out err status; do
				diff -u "$exp.$x" "$work/.$x" > "$k/$x.diff"
			done
		fi
	done
done
exit "$failed"
