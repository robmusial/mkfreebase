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
# tests.sh: run FreeBSD's tests of some directories against the
# programs in an install root, without Kyua (roadmap step 9).  The
# test programs are those that "build.sh tests" installed below the
# test root; their Kyuafiles name them and their interface:
#
#   atf_test_program    ATF test cases (atf-sh scripts or C programs)
#   tap_test_program    a TAP stream on standard output
#   plain_test_program  passes when it exits with status 0
#
# Each ATF test case runs in a directory of its own, with a clean
# environment, the install root first in PATH and a time limit, as
# Kyua runs it.  The results go to a file with one line per test case:
#
#   directory <TAB> program <TAB> case <TAB> result <TAB> reason
#
# where result is passed, failed, skipped, expected_failure or broken.
#
# With -L, the standard output and error of each case that did not
# pass are kept below that directory.
#
# The exit status is 1 when a case failed or was broken, as Kyua's is,
# and 0 otherwise.
#
# Usage: tests.sh -T testroot -R installroot -o results [-L logdir]
#            [-t seconds] directory ...

set -u

testroot=
root=
out=
limit=300
logdir=
while getopts "L:o:R:T:t:" opt; do
	case $opt in
	L)	logdir=$OPTARG ;;
	o)	out=$OPTARG ;;
	R)	root=$OPTARG ;;
	T)	testroot=$OPTARG ;;
	t)	limit=$OPTARG ;;
	*)	echo "usage: tests.sh -T testroot -R root -o results dir ..." >&2
		exit 2 ;;
	esac
done
shift $((OPTIND - 1))
[ -n "$testroot" ] && [ -n "$root" ] && [ -n "$out" ] || {
	echo "tests.sh: -T, -R and -o are required" >&2
	exit 2
}

# The test cases run in directories of their own: make the paths
# absolute.
case $testroot in /*) ;; *) testroot=$(pwd)/$testroot ;; esac
case $root in /*) ;; *) root=$(pwd)/$root ;; esac

atfsh=$testroot/usr/libexec/atf-sh
# The programs under test from the install root come first, then
# FreeBSD's programs that the tests call (build.sh installs the
# testtools group below the test root), then the host's.
tpath=$root/bin:$root/usr/bin:$root/sbin:$root/usr/sbin
tpath=$tpath:$testroot/bin:$testroot/usr/bin:$testroot/sbin
tpath=$tpath:$testroot/usr/sbin:/usr/bin:/bin:/usr/sbin:/sbin
# FreeBSD's sh runs the test scripts where it is in the test root, as
# /bin/sh does on FreeBSD; otherwise the host's.
fsh=$testroot/bin/sh
[ -x "$fsh" ] || fsh=/bin/sh
# The shell that sh's own tests test (bin.sh.test_shell, /bin/sh by
# default, which on FreeBSD is FreeBSD's sh): the installed one, not
# the host's /bin/sh.
atfvars=
if [ -x "$root/bin/sh" ]; then
	atfvars="-v bin.sh.test_shell=$root/bin/sh"
fi
# FreeBSD's timeout(1) from the install root limits each test case.
# It reaps the processes a case leaves behind and waits for them, so
# the case runs under a wrapper ($reap) that writes the exit status of
# the test program to the file named by its $0 and then sends SIGTERM
# to timeout(1), which passes it to all its descendants: what a case
# leaves running is ended when the case ends, as Kyua does.
tmo=$root/bin/timeout
[ -x "$tmo" ] || tmo=$root/usr/bin/timeout
# A group without coreutils uses the copy in the test root.
[ -x "$tmo" ] || tmo=$testroot/bin/timeout
# shellcheck disable=SC2016
reap='"$@"; s=$?; echo $s > "$0"; kill -TERM $PPID 2>/dev/null; exit $s'
# The cases run below $TMPDIR, or /var/tmp when it is not set: /tmp is
# tmpfs on Fedora, where reading a hole through a shared mapping
# allocates it (FreeBSD's cmp(1) maps files), so that cp's tests of
# sparse files would see their files filled in.
if [ -z "${TMPDIR:-}" ] && [ -d /var/tmp ] && [ -w /var/tmp ]; then
	work=/var/tmp
else
	work=${TMPDIR:-/tmp}
fi
work=$(mktemp -d "$work/mkfb-tests.XXXXXX") || exit 1
# On macOS timeout(1) cannot end what a case leaves running once its
# parent has exited: those processes move to launchd, out of reach of
# libmkfb's procctl(PROC_REAP_KILL), where Linux's subreaper and
# FreeBSD's reaper keep them (uniq's "interactive" cases leave
# "yes | uniq" running).  They still have the case's directory as
# their working directory, so lsof(8) finds them before it goes.
# NetBSD and OpenBSD are in the same position: they have no reaper,
# and libmkfb finds a process's descendants by their parents.  Their
# fstat(1) names the processes that have a given directory open.
lsof= fstat=
case $(uname -s) in
Darwin)	[ ! -x /usr/sbin/lsof ] || lsof=/usr/sbin/lsof ;;
NetBSD|OpenBSD)
	[ ! -x /usr/bin/fstat ] || fstat=/usr/bin/fstat ;;
esac
# scrub dir: end what still runs in a case's directory (macOS, NetBSD
# and OpenBSD), and remove a directory that test cases left unreadable
# or with file flags set (chflags(1) where the host has it).
scrub()
{
	local p
	chflags -R 0 "$1" 2>/dev/null
	chmod -R u+rwx "$1" 2>/dev/null
	if [ -n "$lsof" ] && [ -d "$1" ]; then
		for p in $("$lsof" -t +D "$1" 2>/dev/null); do
			[ "$p" != $$ ] && kill -KILL "$p" 2>/dev/null
		done
	fi
	if [ -n "$fstat" ] && [ -d "$1" ]; then
		for p in $(find "$1" -type d -exec "$fstat" {} + 2>/dev/null |
		    awk '$3 ~ /^[0-9]+$/ { print $3 }' | sort -u); do
			[ "$p" != $$ ] && kill -KILL "$p" 2>/dev/null
		done
	fi
	rm -rf "$1"
}
# A signal ends the run; without the exit the shell would go on with
# the next case after the trap.
trap 'scrub "$work"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
: > "$out"

# result dir prog case result reason
result()
{
	printf '%s\t%s\t%s\t%s\t%s\n' "$1" "$2" "$3" "$4" "$5" >> "$out"
}

# keep workdir dir prog case result: keep the output of a case that did
# not pass, when -L names a directory for it.
keep()
{
	local k
	[ -n "$logdir" ] || return 0
	case $5 in
	passed|skipped|expected_failure) return 0 ;;
	esac
	k=$logdir/$(echo "$2" | tr / _)/$3.$4
	mkdir -p "$k" && cp "$1/.stdout" "$1/.stderr" "$k/" 2>/dev/null
	return 0
}

# runenv home command ...: run a command in the environment a test case
# gets, with home as its home and temporary directory.
runenv()
{
	local h="$1"
	shift
	env -i HOME="$h" TMPDIR="$h" PATH="$tpath" TZ=UTC \
	    USER="$(id -un)" LOGNAME="$(id -un)" SHELL="$fsh" \
	    __RUNNING_INSIDE_ATF_RUN=internal-yes-value \
	    ATF_SHELL="$fsh" \
	    ATF_LIBEXECDIR="$testroot/usr/libexec" \
	    ATF_PKGDATADIR="$testroot/usr/share/atf" \
	    "$@"
}

# is_script file: whether file begins with "#!".  dd(1), as OpenBSD's
# head(1) has no -c.
is_script()
{
	[ "$(dd if="$1" bs=2 count=1 2> /dev/null)" = '#!' ]
}

# list_atf program: print "case<TAB>requirements" for each test case.
list_atf()
{
	local prog="$1"
	if is_script "$prog"; then
		runenv "$work" "$atfsh" "$prog" -l
	else
		runenv "$work" "$prog" -l
	fi | awk '
		/^ident: / { if (id != "") print id "\t" req; id = $2; req = "" }
		/^require\.user: / { req = req " user=" $2 }
		/^require\.progs: / { sub(/^require\.progs: /, ""); req = req " progs=" $0 }
		/^timeout: / { req = req " timeout=" $2 }
		END { if (id != "") print id "\t" req }'
}

# run_atf dir program: run every test case of an ATF test program.
run_atf()
{
	local d="$1" p="$2" prog srcdir id req w res reason t p2 missing
	srcdir=$testroot/usr/tests/$d
	prog=$srcdir/$p
	list_atf "$prog" > "$work/cases" 2> "$work/list.err" || true
	if [ ! -s "$work/cases" ]; then
		result "$d" "$p" "-" broken \
		    "cannot list the test cases: $(head -1 "$work/list.err")"
		return
	fi
	while IFS='	' read -r id req; do
		case " $req " in
		*" user=root "*)
			if [ "$(id -u)" != 0 ]; then
				result "$d" "$p" "$id" skipped "requires root"
				continue
			fi ;;
		*" user=unprivileged "*)
			;;
		esac
		missing=
		for p2 in $(echo "$req" | sed -n 's/.*progs=\([^=]*\).*/\1/p'); do
			case $p2 in
			/*) [ -x "$p2" ] || missing="$missing $p2" ;;
			*)  PATH=$tpath command -v "$p2" > /dev/null 2>&1 ||
			    missing="$missing $p2" ;;
			esac
		done
		if [ -n "$missing" ]; then
			result "$d" "$p" "$id" skipped "requires$missing"
			continue
		fi
		t=$(echo "$req" | sed -n 's/.*timeout=\([0-9]*\).*/\1/p')
		[ -n "$t" ] && [ "$t" -gt 0 ] || t=$limit
		w=$work/run
		scrub "$w"
		mkdir -p "$w"
		if is_script "$prog"; then
			(cd "$w" && runenv "$w" "$tmo" -s KILL "$t" \
			    "$fsh" -c "$reap" "$w/.status" "$atfsh" \
			    "$prog" -r "$w/.result" -s "$srcdir" $atfvars "$id" \
			    > "$w/.stdout" 2> "$w/.stderr" < /dev/null)
		else
			(cd "$w" && runenv "$w" "$tmo" -s KILL "$t" \
			    "$fsh" -c "$reap" "$w/.status" "$prog" \
			    -r "$w/.result" -s "$srcdir" $atfvars "$id" \
			    > "$w/.stdout" 2> "$w/.stderr" < /dev/null)
		fi
		if [ -s "$w/.result" ]; then
			res=$(head -1 "$w/.result")
			reason=${res#*: }
			[ "$reason" = "$res" ] && reason=
			res=${res%%:*}
			# The parenthesis is escaped: OpenBSD's sh (ksh)
			# rejects an unescaped one inside ${...}.
			res=${res%%\(*}
		else
			res=broken
			reason="no result; $(tail -1 "$w/.stderr" | cut -c1-200)"
		fi
		case $res in
		expected_*)	res=expected_failure ;;
		esac
		result "$d" "$p" "$id" "$res" "$(echo "$reason" | tr '\t\n' '  ')"
		keep "$w" "$d" "$p" "$id" "$res"
		# Cleanup, as Kyua runs it after each case.
		if is_script "$prog"; then
			(cd "$w" && runenv "$w" "$tmo" -s KILL 60 "$atfsh" \
			    "$prog" -s "$srcdir" "$id:cleanup" \
			    > /dev/null 2>&1 < /dev/null)
		fi
	done < "$work/cases"
}

# script program: print the command that runs a TAP or plain test
# program: FreeBSD's sh for a script whose interpreter is /bin/sh.
script()
{
	case $(head -1 "$1") in
	'#!/bin/sh'|'#!/bin/sh '*|'#! /bin/sh'*)
		echo "$fsh" ;;
	esac
}

# run_tap dir program
run_tap()
{
	local d="$1" p="$2" srcdir w n ok
	srcdir=$testroot/usr/tests/$d
	w=$work/run
	scrub "$w"
	mkdir -p "$w"
	(cd "$w" && runenv "$w" "$tmo" -s KILL "$limit" \
	    "$fsh" -c "$reap" "$w/.status" $(script "$srcdir/$p") "$srcdir/$p" \
	    > "$w/.stdout" 2> "$w/.stderr" < /dev/null)
	awk -v d="$d" -v p="$p" '
		# A plan of no tests skips the program (TAP: "1..0 # skip").
		/^1\.\.0([ \t]|$)/ {
			reason = $0; sub(/^1\.\.0[ \t]*/, "", reason);
			gsub(/\t/, " ", reason);
			printf "%s\t%s\t-\tskipped\t%s\n", d, p, reason;
			count++
		}
		/^ok / || /^not ok / {
			ok = ($1 == "ok");
			line = $0; sub(/^(not )?ok /, "", line);
			n = line; sub(/[ \t].*/, "", n);
			res = ok ? "passed" : "failed";
			reason = "";
			if (match(line, /# *(SKIP|skip)/)) {
				res = "skipped"; reason = substr(line, RSTART);
			} else if (match(line, /# *(TODO|todo)/)) {
				res = ok ? "passed" : "expected_failure";
				reason = substr(line, RSTART);
			} else if (!ok) {
				reason = line; sub(/^[0-9]+[ \t-]*/, "", reason);
			}
			gsub(/\t/, " ", reason);
			printf "%s\t%s\t%s\t%s\t%s\n", d, p, n, res, reason;
			count++
		}
		END { if (count == 0) printf "%s\t%s\t-\tbroken\tno TAP output\n", d, p }
	' "$w/.stdout" >> "$out"
	if awk -F '\t' -v d="$d" -v p="$p" '$1 == d && $2 == p &&
	    ($4 == "failed" || $4 == "broken") { f = 1 } END { exit !f }' \
	    "$out"; then
		keep "$w" "$d" "$p" - failed
	fi
}

# run_plain dir program
run_plain()
{
	local d="$1" p="$2" srcdir w s
	srcdir=$testroot/usr/tests/$d
	w=$work/run
	scrub "$w"
	mkdir -p "$w"
	(cd "$w" && runenv "$w" "$tmo" -s KILL "$limit" \
	    "$fsh" -c "$reap" "$w/.status" $(script "$srcdir/$p") "$srcdir/$p" \
	    > "$w/.stdout" 2> "$w/.stderr" < /dev/null)
	# No status file: timeout(1) ended the program at the time limit.
	s=$(cat "$w/.status" 2>/dev/null || echo "killed at the time limit")
	if [ "$s" = 0 ]; then
		result "$d" "$p" "-" passed ""
	else
		result "$d" "$p" "-" failed "exit status $s"
		keep "$w" "$d" "$p" - failed
	fi
}

# run_dir dir: the test programs that dir's Kyuafile names, then the
# directories it includes (sh's, awk's and bmake's tests are in
# subdirectories that only include() names).  The pipelines run in
# subshells, so the recursion keeps its own $d.
run_dir()
{
	local d="$1" k
	k=$testroot/usr/tests/$d/Kyuafile
	if [ ! -f "$k" ]; then
		result "$d" "-" "-" broken "no Kyuafile"
		return
	fi
	sed -n 's/^\([a-z]*\)_test_program{name="\([^"]*\)".*/\1 \2/p' "$k" |
	while read -r kind p; do
		case $kind in
		atf)	run_atf "$d" "$p" ;;
		tap)	run_tap "$d" "$p" ;;
		plain)	run_plain "$d" "$p" ;;
		*)	result "$d" "$p" "-" broken "unknown interface $kind" ;;
		esac
	done
	sed -n 's|^include("\(.*\)/Kyuafile")$|\1|p' "$k" |
	while read -r sub; do
		(run_dir "$d/$sub")
	done
}

for d in "$@"; do
	run_dir "$d"
done

awk -F '\t' '{ n[$4]++; t++ }
    END {
	printf "%d test cases:", t;
	for (r in n) printf " %d %s", n[r], r;
	printf "\n"
	exit (n["failed"] + n["broken"] > 0)
    }' "$out"
