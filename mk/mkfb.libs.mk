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
# mkfreebase: what each LIBADD name links on another system.
#
# FreeBSD's share/mk/src.libnames.mk sets DPADD_<lib> and LDADD_<lib>
# with ?=, so the values here take precedence.  Three kinds:
#
# - FreeBSD libraries built by build.sh into the stage directory (libxo,
#   libmd, libsbuf and others): FreeBSD's defaults, found through
#   LIBDESTDIR and the -L of mkfb.post.mk.
# - Libraries the host has (decided 2026-12-19: use the host's for
#   now): no dependency file, the host's name.
# - FreeBSD libraries whose functions the compatibility library
#   provides: nothing.

# Host libraries.
_MKFB_HOSTLIBS=	bz2 crypt crypto lzma m magic ncursesw pam pthread \
		termcapw tinfow z zstd
# FreeBSD's own libraries that the other hosts emulate or do without.
.if ${.MAKE.OS} == "FreeBSD"
_MKFB_HOSTLIBS+=	bsdxml geom ipsec jail kvm util
.endif
# libedit: the host's, unless build.sh built FreeBSD's into the stage
# because the host has none.
.if !exists(${MKFB_STAGE}/usr/lib/libedit.a)
_MKFB_HOSTLIBS+=	edit
.endif
.for _l in ${_MKFB_HOSTLIBS}
DPADD_${_l}=
LDADD_${_l}=	-l${_l}
LIB${_l:tu}=
.endfor
# The host's C library and C++ runtime: no dependency file.
LIBC=
LIBCPLUSPLUS=
LIBGCC=
LIBSSP_NONSHARED=
.if ${.MAKE.OS} == "Linux"
LDADD_termcapw=	-ltinfo
LDADD_tinfow=	-ltinfo
.elif ${.MAKE.OS} == "Darwin"
LDADD_termcapw=	-lncurses
LDADD_tinfow=	-lncurses
LDADD_ncursesw=	-lncurses
LDADD_crypt=
.elif ${.MAKE.OS} == "NetBSD"
# NetBSD's own curses and terminfo libraries, not ncurses.
LDADD_termcapw=	-lterminfo
LDADD_tinfow=	-lterminfo
LDADD_ncursesw=	-lcurses -lterminfo
.elif ${.MAKE.OS} == "OpenBSD"
# OpenBSD's curses is ncurses.  Its crypt(3), in the C library, has
# bcrypt only; FreeBSD's libcrypt is in the stage (build.sh).
LDADD_termcapw=	-lcurses
LDADD_tinfow=	-lcurses
LDADD_ncursesw=	-lcurses
LDADD_crypt=	-lcrypt -lmd
.endif
# FreeBSD's libedit in the stage is static and needs the terminal
# library that FreeBSD's libedit links with.
.if exists(${MKFB_STAGE}/usr/lib/libedit.a)
LDADD_edit=	-ledit ${LDADD_tinfow}
.endif
# The same for FreeBSD's liblzma and libzstd (src.libnames.mk adds
# their _DP_ libraries only to static programs): liblzma's SHA-256 is
# libmd's.
.if exists(${MKFB_STAGE}/usr/lib/liblzma.a)
LDADD_lzma=	-llzma -lmd -lpthread
.endif
# FreeBSD builds libzstd as a private library (libprivatezstd).
.if exists(${MKFB_STAGE}/usr/lib/libprivatezstd.a)
LDADD_zstd=	-lprivatezstd -lpthread
.endif

# Provided by the compatibility library (libmkfb and FreeBSD's
# libegacy), or by the host's libc.
# libfetch is static: the program links its libraries too, OpenSSL's
# when it is built with them (_MKFB_LDADD_SSL, set in mkfb.post.mk
# once MK_OPENSSL is known).
.if exists(${MKFB_STAGE}/usr/lib/libfetch.a)
LDADD_fetch=	-lfetch ${_MKFB_LDADD_SSL} -lmd
.endif
# FreeBSD's libmagic, with FreeBSD's magic database below the install root,
# is static: zlib, for compressed files.
.if exists(${MKFB_STAGE}/usr/lib/libmagic.a)
LDADD_magic=	-lmagic -lz
.endif
# FreeBSD's libmp (telnet's public key authentication) is static and
# uses OpenSSL's BIGNUM functions.
.if exists(${MKFB_STAGE}/usr/lib/libmp.a)
LDADD_mp=	-lmp -lcrypto
.endif
# FreeBSD's libbsddialog is static and draws with ncurses.
.if exists(${MKFB_STAGE}/usr/lib/libprivatebsddialog.a)
LDADD_bsddialog=	-lprivatebsddialog ${LDADD_ncursesw} ${LDADD_tinfow}
.endif
# The ncurses programs (usr.bin/ncurses) use ncurses' internal
# functions, so they link FreeBSD's own terminfo library, built static
# in its object directory and not staged (mk/src.conf); the other
# programs link the host's.
.if ${RELDIR:U} == "usr.bin/ncurses"
LDADD_tinfow=	${OBJTOP}/lib/ncurses/tinfo/libtinfow.a
.endif
# FreeBSD's libarchive (tar, cpio, unzip, bsdcat) is static: the
# programs link its compression libraries, libmd, and OpenSSL's
# libcrypto where the host has OpenSSL.  It is built without expat
# (compat/override/lib/libarchive), so without bsdxml.
.if exists(${MKFB_STAGE}/usr/lib/libarchive.a)
LDADD_archive=	-larchive ${LDADD_z} ${LDADD_bz2} ${LDADD_lzma} ${LDADD_zstd}
.if !defined(WITHOUT_OPENSSL)
LDADD_archive+=	-lcrypto
.endif
LDADD_archive+=	-lmd
# On FreeBSD it is built with FreeBSD's own configuration, which reads
# XAR archives with the host's libbsdxml.
.if ${.MAKE.OS} == "FreeBSD"
LDADD_archive+=	${LDADD_bsdxml}
.endif
.endif
.if ${.MAKE.OS} != "FreeBSD"
DPADD_bsdxml=
LDADD_bsdxml=
.endif
# FreeBSD's libldns (host, drill) is static and uses OpenSSL.
.if exists(${MKFB_STAGE}/usr/lib/libprivateldns.a)
LDADD_ldns=	-lprivateldns -lssl -lcrypto
.endif
# FreeBSD's libssh (OpenSSH) is static: the programs link the libraries
# it uses, and on Linux libresolv, which has __b64_ntop and __b64_pton.
.if exists(${MKFB_STAGE}/usr/lib/libprivatessh.a)
LDADD_ssh=	-lprivatessh ${LDADD_ldns} -lcrypto ${LDADD_crypt} ${LDADD_z}
.if ${.MAKE.OS} == "Linux"
LDADD_ssh+=	-lresolv
.endif
.endif
# Without PAM's headers (WITHOUT_PAM, from the feature tests) the
# programs that need PAM are not built; the ones that use it for one
# part only (telnet's SRA authentication) are built without that part
# and link no PAM library.
.if defined(WITHOUT_PAM)
LDADD_pam=
.endif
# On FreeBSD, the host's own libgeom, libkvm, libjail, libutil and
# libipsec are linked, as FreeBSD's defaults (src.libnames.mk) have it.
.if ${.MAKE.OS} != "FreeBSD"
# FreeBSD's libgeom reads the configuration of the kernel's GEOM layer,
# which the hosts do not have; it is not built.  fstyp, built without
# ZFS, names it and calls none of it.  A program that calls it fails to
# link.
DPADD_geom=
LDADD_geom=
# libkvm and libjail: the part of each that programs use off FreeBSD
# is in libmkfb (compat/kvm.c, compat/kinfo_proc.c, compat/jail.c),
# which every program links.  libkvm reads processes from the host
# (/proc on Linux, sysctl on macOS); there are no jails.
DPADD_kvm=
LDADD_kvm=
DPADD_jail=
LDADD_jail=
# FreeBSD's libipsec is not built (nc is built without IPsec).
DPADD_ipsec=
LDADD_ipsec=
_MKFB_COMPATLIBS=	util casper
.else
_MKFB_COMPATLIBS=	casper
.endif
_MKFB_COMPATLIBS+=	cap_dns cap_fileargs cap_grp cap_net \
			cap_netdb cap_pwd cap_sysctl cap_syslog
.for _l in ${_MKFB_COMPATLIBS}
DPADD_${_l}=
LDADD_${_l}=
.endfor
