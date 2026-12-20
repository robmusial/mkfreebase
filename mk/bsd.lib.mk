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
# mkfreebase: build a FreeBSD library for another system, static only.
# FreeBSD's libraries are linked into the programs and never installed,
# so that they cannot clash with the host's libraries of the same name
# (glibc has a libutil, for one).  The exceptions are the libraries
# that programs load at run time (build.sh's shared_libs, passed as
# MKFB_SHARED_LIBS): they are built shared as well, as on FreeBSD, and
# installed below the install root.

.include "mkfb.pre.mk"
.if ${MKFB_SHARED_LIBS:U:M${RELDIR:U}} == ""
NO_PIC=		yes
.else
_MKFB_SHARED=	yes
.endif
.include "${MKFB_FREEBSD_MK}/bsd.lib.mk"
.include "mkfb.post.mk"
