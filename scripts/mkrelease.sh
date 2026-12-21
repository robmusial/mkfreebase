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
# mkrelease.sh: make the source release of one group (roadmap step
# 18): mkfreebase-<group>-<version>.tar.xz and CHECKSUM.SHA512.<name>
# in the output directory.
#
# The release holds the committed state of the repository (HEAD), not
# the working tree: the project's build infrastructure, compatibility
# library, the documents the README names, and the patches and test
# cases of the group's directories, and the FreeBSD sources that the
# manifest release/<group>.files lists, from the submodule's HEAD.  It
# also holds NOTICES, which build.sh notices=<group> writes from a
# build of the group, so the group must be built from the same commit
# first.
#
# The archive is the same for the same commit wherever GNU tar makes
# it: names sorted, owner 0, and every file with the time of the
# commit.  The signature is made separately (scripts/sign-release.sh).
#
# Usage: mkrelease.sh [-o outdir] group

set -eu

die()
{
	echo "mkrelease.sh: $*" >&2
	exit 1
}

top=$(cd "$(dirname "$0")/.." && pwd -P)
out=$top/obj/release
while getopts o: opt; do
	case $opt in
	o)	out=$OPTARG ;;
	*)	die "usage: mkrelease.sh [-o outdir] group" ;;
	esac
done
shift $((OPTIND - 1))
[ $# -eq 1 ] || die "usage: mkrelease.sh [-o outdir] group"
g=$1
manifest=$top/release/$g.files
[ -f "$manifest" ] || die "no manifest $manifest (build.sh manifest=$g)"
[ -f "$top/groups/$g" ] || die "unknown group: $g"

cd "$top"
[ -z "$(git status --porcelain --untracked-files=no)" ] ||
    die "the working tree has uncommitted changes; commit them first"
version=$(./build.sh version)
name=mkfreebase-$g-$version
epoch=$(git log -1 --format=%ct HEAD)

# NOTICES from a build of this commit.
notices=$(./build.sh show-params | sed -n 's/^object dir: *//p')/logs/$g/NOTICES
./build.sh notices="$g" > /dev/null || die "build.sh notices=$g failed"
[ -s "$notices" ] || die "no $notices"

mkdir -p "$out"
out=$(cd "$out" && pwd -P)
work=$out/$name
rm -rf "$work"
mkdir -p "$work"

# The project's files.  Of the patches and the project's test cases,
# those of the release's directories only: a patch for a file the
# release does not hold cannot apply (build.sh check-patches).
own=
for d in $(sed -e 's/#.*//' -e 's/^\([^[:space:]]*\).*/\1/' -e '/^$/d' \
    "groups/$g" groups/testtools); do
	[ -z "$(git ls-files "patches/$d")" ] || own="$own patches/$d"
	[ -z "$(git ls-files "tests/$d")" ] || own="$own tests/$d"
done
# shellcheck disable=SC2086
git archive --format=tar HEAD -- \
    build.sh LICENSE README.md ROADMAP.md compat mk scripts \
    notes/build-design.md notes/decisions.md notes/facts.md \
    notes/platforms.md "notes/$g-review.md" tests/README \
    tests/FREEBSD tests/NOTBUILT $own \
    "groups/$g" groups/testtools "release/$g.files" release/REVISION \
    upstream/README | tar -x -C "$work" -f -
mkdir -p "$work/patches"

# The FreeBSD sources the manifest lists: dir/ is a whole tree, dir/*
# the files directly in dir.
sed -e '/^#/d' -e '/^$/d' "$manifest" | while read -r e; do
	case $e in
	*/)	echo "$e" ;;
	*/\*)	echo ":(glob)$e" ;;
	*)	echo "$e" ;;
	esac
done > "$out/$name.pathspecs"
mkdir -p "$work/upstream/freebsd"
# shellcheck disable=SC2046
git -C upstream/freebsd archive --format=tar HEAD -- \
    $(cat "$out/$name.pathspecs") | tar -x -C "$work/upstream/freebsd" -f -
rm -f "$out/$name.pathspecs"

cp "$notices" "$work/NOTICES"

# Every file with the time of the commit.
case $(uname) in
Darwin|*BSD)	stamp=$(date -u -r "$epoch" +%Y%m%d%H%M.%S) ;;
*)		stamp=$(date -u -d "@$epoch" +%Y%m%d%H%M.%S) ;;
esac
find "$work" -exec env TZ=UTC touch -h -t "$stamp" {} +

tarball=$name.tar.xz
if tar --version 2>/dev/null | grep -q 'GNU tar'; then
	tar -C "$out" --sort=name --format=pax \
	    --pax-option=exthdr.name=%d/PaxHeaders/%f,delete=atime,delete=ctime \
	    --mtime="@$epoch" --owner=0 --group=0 --numeric-owner \
	    -cf - "$name"
else
	(cd "$out" && find "$name" | LC_ALL=C sort |
	    tar --uid 0 --gid 0 --numeric-owner -n -cf - -T -)
fi | xz -9 -T1 > "$out/$tarball.new"
mv -f "$out/$tarball.new" "$out/$tarball"
rm -rf "$work"

# Checksums in the form of FreeBSD's CHECKSUM.SHA512 files.
(cd "$out" &&
    if command -v sha512sum > /dev/null 2>&1; then
	    sha512sum "$tarball" | awk '{ print "SHA512 (" $2 ") = " $1 }'
    else
	    shasum -a 512 "$tarball" | awk '{ print "SHA512 (" $2 ") = " $1 }'
    fi > "CHECKSUM.SHA512-$name")
echo "$out/$tarball"
echo "$out/CHECKSUM.SHA512-$name"
