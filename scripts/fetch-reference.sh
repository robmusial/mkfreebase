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
# fetch-reference.sh: fetch the NetBSD sources that mkfreebase keeps
# as the model for its build infrastructure into reference/.  They
# are not tracked by git.  FreeBSD's sources, the project's upstream,
# are the git submodule upstream/freebsd and are not fetched here.
#
# Usage: scripts/fetch-reference.sh [component ...]
#
# Components (default: netbsd-sets):
#   netbsd-sets     NetBSD release source sets, verified against
#                   distinfo, extracted to
#                   reference/netbsd/<release>/src without their CVS
#                   metadata
#   netbsd-history  blobless git clone of NetBSD's git mirror, release
#                   branch, at reference/netbsd/history (optional)
#
# The versions can be overridden from the environment; see the
# assignments below.  A component whose target directory exists is
# skipped; remove the directory to fetch it again.

set -eu

NETBSD_RELEASE=${NETBSD_RELEASE:-11.1}
NETBSD_BRANCH=${NETBSD_BRANCH:-netbsd-11}
NETBSD_SETS=${NETBSD_SETS:-"src gnusrc sharesrc syssrc"}
NETBSD_MIRROR=${NETBSD_MIRROR:-https://cdn.netbsd.org/pub/NetBSD}
NETBSD_GIT=${NETBSD_GIT:-https://github.com/NetBSD/src}

progname=${0##*/}
topdir=$(cd "$(dirname "$0")/.." && pwd)
REFERENCE=${REFERENCE:-$topdir/reference}
DISTINFO=$topdir/distinfo

die()
{
	printf '%s: %s\n' "$progname" "$*" >&2
	exit 1
}

msg()
{
	printf '%s: %s\n' "$progname" "$*"
}

# Print the SHA512 digest of a file in hexadecimal.
sha512()
{
	if command -v sha512sum >/dev/null 2>&1; then
		sha512sum "$1" | awk '{ print $1 }'
	elif command -v shasum >/dev/null 2>&1; then
		shasum -a 512 "$1" | awk '{ print $1 }'
	elif command -v openssl >/dev/null 2>&1; then
		openssl dgst -sha512 -r "$1" | awk '{ print $1 }'
	else
		die "no SHA512 program found (sha512sum, shasum, openssl)"
	fi
}

download()
{
	if command -v curl >/dev/null 2>&1; then
		curl -fL --proto '=https' -o "$2" "$1"
	elif command -v ftp >/dev/null 2>&1; then
		ftp -o "$2" "$1"	# NetBSD, FreeBSD and OpenBSD ftp(1)
	else
		die "no download program found (curl, ftp)"
	fi
}

# Check a distfile against its entry in distinfo.
verify()
{
	name=$1
	file=$2
	want=$(awk -v n="($name)" '$1 == "SHA512" && $2 == n { print $4 }' \
	    "$DISTINFO")
	[ -n "$want" ] || die "$name: no SHA512 entry in distinfo"
	have=$(sha512 "$file")
	[ "$have" = "$want" ] || die "$name: SHA512 mismatch (got $have)"
}

fetch_netbsd_sets()
{
	rel=$NETBSD_RELEASE
	dist=$REFERENCE/distfiles/netbsd-$rel
	dest=$REFERENCE/netbsd/$rel/src
	if [ -d "$dest" ]; then
		msg "netbsd-sets: $dest exists, skipped"
		return 0
	fi
	mkdir -p "$dist"
	for set in $NETBSD_SETS; do
		file=$dist/$set.tgz
		if [ ! -f "$file" ]; then
			msg "netbsd-sets: fetching $set.tgz"
			download "$NETBSD_MIRROR/NetBSD-$rel/source/sets/$set.tgz" \
			    "$file.part"
			mv "$file.part" "$file"
		fi
		verify "netbsd-$rel/$set.tgz" "$file"
		msg "netbsd-sets: $set.tgz verified"
	done
	stage=$REFERENCE/netbsd/$rel/.stage
	rm -rf "$stage"
	mkdir -p "$stage"
	for set in $NETBSD_SETS; do
		msg "netbsd-sets: extracting $set.tgz"
		tar -xzf "$dist/$set.tgz" -C "$stage"
	done
	[ -d "$stage/usr/src" ] || die "netbsd-sets: no usr/src in the sets"
	find "$stage/usr/src" -type d -name CVS -prune -exec rm -rf {} +
	mv "$stage/usr/src" "$dest"
	rm -rf "$stage"
	msg "netbsd-sets: NetBSD $rel sources in $dest"
}

fetch_netbsd_history()
{
	dest=$REFERENCE/netbsd/history
	if [ -d "$dest" ]; then
		msg "netbsd-history: $dest exists, skipped"
		return 0
	fi
	mkdir -p "$REFERENCE/netbsd"
	msg "netbsd-history: cloning $NETBSD_BRANCH from $NETBSD_GIT"
	git clone --filter=blob:none --single-branch --branch "$NETBSD_BRANCH" \
	    "$NETBSD_GIT" "$dest"
}

[ $# -gt 0 ] || set -- netbsd-sets

for component; do
	case $component in
	netbsd-sets)	fetch_netbsd_sets ;;
	netbsd-history)	fetch_netbsd_history ;;
	*)		die "unknown component: $component" ;;
	esac
done
