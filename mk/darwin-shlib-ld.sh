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
# darwin-shlib-ld.sh cc [args]: link a shared library on macOS with the
# options that FreeBSD's share/mk/bsd.lib.mk gives GNU ld
# (mk/mkfb.post.mk sets _LD to this script).  -Wl,-soname,name becomes
# Apple's -Wl,-install_name,name; GNU ld's warning options, which have
# no equivalent there, are left out; -shared is clang's -dynamiclib.
# The install name does not matter for a library that is only
# preloaded (DYLD_INSERT_LIBRARIES), so the bare name is kept.

set -eu

cc=$1
shift
for a do
	shift
	case $a in
	-Wl,-soname,*)
		set -- "$@" "-Wl,-install_name,${a#-Wl,-soname,}" ;;
	-Wl,--fatal-warnings|-Wl,--no-fatal-warnings|-Wl,--warn-shared-textrel)
		;;
	-shared)
		set -- "$@" -dynamiclib ;;
	*)
		set -- "$@" "$a" ;;
	esac
done
exec "$cc" "$@"
