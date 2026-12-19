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
# mkfreebase: settings read before FreeBSD's bsd.prog.mk or bsd.lib.mk.
# The variables MKFB_* come from the bmake wrapper that build.sh writes.

.if !defined(MKFB_FREEBSD_MK) || !defined(MKFB_STAGE)
.error This build must be run through build.sh or the bmake wrapper it writes.
.endif

# What does not work on other systems; FreeBSD's
# tools/build/mk/Makefile.boot.pre sets the same.
NO_SHARED:=	no
MK_PIE:=	no
MK_RETPOLINE:=	no
MK_DEBUG_FILES:=no

# FreeBSD's libraries and the compatibility library are found in the
# stage directory, never in DESTDIR, which is the install root.
LIBDESTDIR:=	${MKFB_STAGE}

# Ownership.  Without root, files belong to the user who installs
# (FreeBSD's INSTALL_AS_USER, set in mk/src.conf).  As root on Linux,
# FreeBSD's group wheel does not exist; use group 0.
.if ${.MAKE.OS} == "Linux"
.for x in BIN CONF DOC DTB INFO KMOD LIB MAN NLS SHARE
$xGRP?=		0
.endfor
.endif

.include "mkfb.libs.mk"
