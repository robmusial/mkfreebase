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
# hostcc.sh cc [args]: compile and link a program that a directory's
# Makefile builds with ${HOST_CC} and no libraries, and runs during
# the build (csh's gethost; ncurses' make_keys and make_hash).  It sees libmkfb's headers through
# ${CFLAGS}, so it needs libmkfb and FreeBSD's libegacy, which are
# added after the sources and objects; MKFB_STAGE is set by build.sh's
# bmake wrapper.

set -eu

# A compile without linking (-c) needs no libraries.  ncurses' tinfo
# builds its library and its helpers (make_keys, make_hash) with the
# same ${CC}, so the script is its compiler for both.
for a; do
	[ "$a" != -c ] || exec "$@"
done

case $(uname -s) in
Darwin)	exec "$@" -L"$MKFB_STAGE/usr/lib" -lmkfb -legacy -lresolv -liconv ;;
Linux)	exec "$@" -L"$MKFB_STAGE/usr/lib" -lmkfb -legacy -lresolv -pthread ;;
*)	exec "$@" -L"$MKFB_STAGE/usr/lib" -lmkfb -legacy -lmkfb -pthread ;;
esac
