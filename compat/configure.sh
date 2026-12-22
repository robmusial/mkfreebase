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
# configure.sh: feature tests for mkfreebase's compatibility library.
# Each test compiles, and where needed links, a small program with the
# target compiler, and records the result as a MKFB_HAVE_ macro in a header
# (decided 2026-12-19: a sh script, no autoconf).  The compatibility
# headers include that header.
#
# Usage: compat/configure.sh cc output-header

set -u
cc=$1
out=$2
tmp=$(mktemp -d "${TMPDIR:-/tmp}/mkfb-configure.XXXXXX") || exit 1
trap 'rm -rf "$tmp"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
log=$out.log
: > "$log"

# check name type code [libs]: type is "compile" or "link"; code is a
# C translation unit; libs are linked after it.
check()
{
	local name="$1" type="$2" code="$3" libs="${4:-}" flags
	printf '%s\n' "$code" > "$tmp/t.c"
	if [ "$type" = link ]; then
		flags="-o $tmp/t"
	else
		flags="-c -o $tmp/t.o"
	fi
	echo "== $name" >> "$log"
	# shellcheck disable=SC2086
	if $cc $flags "$tmp/t.c" $libs >> "$log" 2>&1; then
		echo "#define $name 1"
	else
		echo "/* #undef $name */"
	fi
}

{
echo "/* Written by mkfreebase's compat/configure.sh; do not edit. */"
echo "#ifndef _MKFB_CONFIG_H_"
echo "#define _MKFB_CONFIG_H_"
. "$(dirname "$0")/tests.sh"
echo "#endif"
} > "$out.tmp" || exit 1
# Replace the header only when it changes: every source that includes
# it depends on it, and a new time stamp would rebuild them all.
if cmp -s "$out.tmp" "$out"; then
	rm -f "$out.tmp"
else
	mv "$out.tmp" "$out"
fi
