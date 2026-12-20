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
# record-freebsd.sh: record what the project's test cases
# (tests/<dir>/<case>.sh) do on a FreeBSD system, for
# scripts/compare.sh.  The cases are copied to the host over ssh, each
# runs there as compare.sh runs it (a directory of its own with a
# copy of the case's data files, as HOME and TMPDIR, standard input
# from /dev/null, TZ=UTC, no locale variables) with FreeBSD's own
# programs (/bin, /usr/bin, /sbin, /usr/sbin) and /bin/sh, and its standard
# output, standard error and exit status are written next to it as
# <case>.out, <case>.err and <case>.status.  tests/FREEBSD records the
# release they were recorded on.
#
# The host must run the FreeBSD release of the submodule
# (sys/conf/newvers.sh), patch level aside; -f records on another.
#
# Usage: record-freebsd.sh [-f] host directory ...

set -eu

top=$(cd "$(dirname "$0")/.." && pwd -P)
force=
while getopts f opt; do
	case $opt in
	f)	force=1 ;;
	*)	echo "usage: record-freebsd.sh [-f] host dir ..." >&2
		exit 2 ;;
	esac
done
shift $((OPTIND - 1))
if [ $# -lt 2 ]; then
	echo "usage: record-freebsd.sh [-f] host dir ..." >&2
	exit 2
fi
host=$1
shift

want=$(sed -n 's/^REVISION="\(.*\)"/\1/p' \
    "$top/upstream/freebsd/sys/conf/newvers.sh")-RELEASE
have=$(ssh "$host" freebsd-version -u)
case $have in
"$want"|"$want"-p*)	;;
*)	if [ -z "$force" ]; then
		echo "record-freebsd.sh: $host runs $have, not $want" >&2
		exit 1
	fi ;;
esac

for d in "$@"; do
	[ -d "$top/tests/$d" ] || {
		echo "record-freebsd.sh: no tests/$d" >&2
		exit 1
	}
done

# A directory of its own on the host, which the remote script removes.
rdir=$(ssh "$host" mktemp -d /tmp/mkfb-record.XXXXXX)
(cd "$top/tests" && tar -cf - "$@") | ssh "$host" tar -C "$rdir" -xf -
# shellcheck disable=SC2029
ssh "$host" /bin/sh -s "$rdir" "$@" <<'REMOTE'
set -eu
rdir=$1
shift
for d in "$@"; do
	for c in "$rdir/$d"/*.sh; do
		[ -f "$c" ] || continue
		w=$rdir/.run
		rm -rf "$w"
		mkdir -p "$w"
		[ ! -d "$rdir/$d/data" ] || cp -R "$rdir/$d/data/." "$w/"
		set +e
		(cd "$w" && env -i HOME="$w" TMPDIR="$w" \
		    PATH=/bin:/usr/bin:/sbin:/usr/sbin TZ=UTC \
		    USER="$(id -un)" LOGNAME="$(id -un)" \
		    timeout -s KILL 60 /bin/sh "$c" \
		    > "${c%.sh}.out" 2> "${c%.sh}.err" < /dev/null)
		echo $? > "${c%.sh}.status"
		set -e
		chmod -R u+rwx "$w"
	done
done
rm -rf "$rdir/.run"
REMOTE
# shellcheck disable=SC2029
ssh "$host" "cd $rdir && find . -name '*.out' -o -name '*.err' \
    -o -name '*.status' | tar -cf - -T - && rm -rf $rdir" |
    tar -C "$top/tests" -xf -
{
	# The file carries the project's license header, as its other
	# data files do: the first 26 lines of this script.
	sed -n '2,26p' "$0"
	echo "#"
	echo "# The FreeBSD release the outputs below tests/ were recorded on,"
	echo "# by scripts/record-freebsd.sh."
	echo "$have $(ssh "$host" uname -m)"
} > "$top/tests/FREEBSD"
echo "recorded on $(tail -1 "$top/tests/FREEBSD")"
