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
# libmkfb: mkfreebase's compatibility library.  It adds what FreeBSD's
# libegacy (tools/build) lacks for full programs.  Sources from
# FreeBSD's tree are compiled unchanged through .PATH; the project's
# own sources are in this directory.

.include <bsd.compiler.mk>

LIB=		mkfb
SRCS=		mkfb.c
# stdbuf(1) preloads libstdbuf from the install root.
SRCS+=		stdbuf_env.c

# On FreeBSD the host's C library and FreeBSD's libraries have
# everything the rest of this library emulates; only mkfb.c is built.
.if ${.MAKE.OS} != "FreeBSD"
SRCS+=		acl.c audit.c beneath.c cfmakesane.c chflags.c chflagsat.c conf.c copy_file_range.c cpuset.c \
		devname.c feature_present.c getosreldate.c getpeereid.c glob.c \
		jail.c kinfo_proc.c kvm.c rlimit.c vmstats.c \
		iswrune.c kqueue.c langinfo.c \
		loginclass.c lpathconf.c mac.c nextwctype.c passwd.c procctl.c \
		qsort_b.c setutxdb.c signal.c statfs.c sysctl.c undelete.c utmpx.c \
		darwin_sysctl.c dirent.c pipe2.c strftime.c wstdio.c \
		err.c strerror.c stat.c termios.c extattr.c funopen.c getpwent_r.c opath.c \
		strtol.c \
		ppoll.c procdesc.c recallocarray.c darwin_open.c \
		devfd.c crypt.c darwin_stat.c setproctitle.c gai_strerror.c \
		c_locale.c ypdomain.c darwin_socket.c closefrom.c b64.c \
		catgets.c innetgr.c setlocale.c sigsetmask.c strptime.c strptime_l.c rpcent.c rresvport.c rcmd.c \
		mkfb_fstab.c mkfb_ttyent.c mkfb_rthdr.c mkfb_vis.c \
		mkfb_realpath.c mkfb_exec.c stdout_fbf.c
# realpath.c includes <libsys.h> and <ssp/ssp.h>, which only FreeBSD
# has; mkfb_realpath.c defines their guards, so that they are found
# and add nothing.
CFLAGS.mkfb_realpath.c+=	-I${SRCTOP}/lib/libc/stdlib \
		-idirafter ${SRCTOP}/lib/libsys -idirafter ${SRCTOP}/include
CFLAGS.mkfb_exec.c+=	-I${SRCTOP}/lib/libc/gen -I${.CURDIR}/override/compat
CFLAGS.mkfb_vis.c+=	-I${SRCTOP}/contrib/libc-vis -I${.CURDIR}/override/compat \
		-DHAVE_VIS=0 -DHAVE_SVIS=0
CFLAGS.mkfb_fstab.c+=	-I${SRCTOP}/lib/libc/gen -I${.CURDIR}/override/compat
CFLAGS.mkfb_ttyent.c+=	-I${SRCTOP}/lib/libc/gen
CFLAGS.mkfb_rthdr.c+=	-I${SRCTOP}/lib/libc/net
CFLAGS.b64.c+=	-I${SRCTOP}/lib/libc/net

# NetBSD's process table and counters, read with NetBSD's own headers
# (compat/netbsd_native.c).  NetBSD has FreeBSD's acl(3) and
# extattr(2) interfaces itself.
.if ${.MAKE.OS} == "NetBSD"
SRCS:=		${SRCS:Nacl.c:Nextattr.c:Nsetproctitle.c}
SRCS+=		netbsd_native.c setresuid.c iconv_netbsd.c
.PATH:		${SRCTOP}/lib/libc/gen
SRCS+=		readpassphrase.c
CFLAGS.readpassphrase.c+=	-I${.CURDIR}/override/compat -D_PASSWORD_LEN=128
CFLAGS.netbsd_native.c+=	-DMKFB_NATIVE
.endif

# OpenBSD's process table, counters and file systems, read with
# OpenBSD's own headers (compat/openbsd_native.c), and FreeBSD's
# utmpx(3) on OpenBSD's utmp(5) files (compat/utmpx_openbsd.c).
# crypt_set_format(3) is FreeBSD's libcrypt's there (build.sh).
.if ${.MAKE.OS} == "OpenBSD"
SRCS:=		${SRCS:Nsetproctitle.c:Nsetutxdb.c:Nutmpx.c:Ncrypt.c}
SRCS+=		openbsd_native.c utmpx_openbsd.c
# strnstr(3), ffsl(3) and fmtcheck(3), which OpenBSD's C library
# lacks.
.PATH:		${SRCTOP}/lib/libc/string ${SRCTOP}/lib/libc/gen
SRCS+=		strnstr.c ffsl.c fmtcheck.c
CFLAGS.fmtcheck.c+=	'-D__weak_reference(sym,alias)=' -D__fmtcheck=fmtcheck
# FreeBSD's mkstemp(3) family, under the names
# compat/include/common/stdlib.h gives them.
.PATH:		${SRCTOP}/lib/libc/stdio
SRCS+=		mktemp.c
CFLAGS.mktemp.c+=	'-D__warn_references(sym,msg)='
# BIND 8's parsing of DNS messages, for dma(8)
# (compat/include/openbsd/arpa/nameser.h).
.PATH:		${SRCTOP}/lib/libc/nameser
SRCS+=		ns_name.c ns_netint.c ns_parse.c
.for _s in ns_name.c ns_netint.c ns_parse.c
CFLAGS.${_s}+=	-I${SRCTOP}/lib/libc/include
.endfor
CFLAGS.openbsd_native.c+=	-DMKFB_NATIVE
.endif

# FreeBSD's fflagstostr(3) and strtofflags(3), with FreeBSD's names for
# the file flags; FreeBSD's tools/build has them for Linux only.
.if ${.MAKE.OS} == "NetBSD" || ${.MAKE.OS} == "OpenBSD"
.PATH:		${SRCTOP}/lib/libc/gen
SRCS+=		strtofflags.c
# secure_getenv(3), which libegacy's db(3) calls; FreeBSD's tools/build
# builds it for macOS only.
.PATH:		${SRCTOP}/tools/build/cross-build
SRCS+=		secure_getenv.c
# FreeBSD's fls(3) family; tools/build builds it for Linux only.
.PATH:		${SRCTOP}/lib/libc/string
SRCS+=		fls.c flsl.c flsll.c
SRCS+=		beneath_bsd.c fdscandir.c seekhole.c
.endif

# FreeBSD's regex(3), libc's build (compat/include/common/regex.h).
.PATH:		${SRCTOP}/lib/libc/regex
SRCS+=		regcomp.c regerror.c regexec.c regfree.c
CFLAGS.regcomp.c+=	-DPOSIX_MISTAKE \
		-include ${.CURDIR}/override/compat/runelocale.h
CFLAGS.regexec.c+=	-DPOSIX_MISTAKE

# FreeBSD's error messages, keyed by name (compat/errlst.awk).
SRCS+=		mkfb_errlst.c
CLEANFILES+=	mkfb_errlst.c
mkfb_errlst.c: ${.CURDIR}/errlst.awk ${SRCTOP}/sys/sys/errno.h \
    ${SRCTOP}/lib/libc/gen/errlst.c
	${AWK:Uawk} -f ${.CURDIR}/errlst.awk ${SRCTOP}/sys/sys/errno.h \
	    ${SRCTOP}/lib/libc/gen/errlst.c > ${.TARGET}

# From FreeBSD's C library and libutil, unchanged, where the host
# lacks them.
.PATH:		${SRCTOP}/lib/libc/gen ${SRCTOP}/lib/libutil
SRCS+=		disklabel.c
.if ${.MAKE.OS} == "Linux"
SRCS+=		getbsize.c
# FreeBSD's dirname(3), basename(3) and mkstemp(3) family, under the
# names compat/include/linux/libgen.h and compat/include/common/stdlib.h
# give them.  The
# open(2) flags the host lacks cannot be passed in, so they are zero
# here, and the link-time warning for mktemp(3) is FreeBSD's only.
SRCS+=		basename.c dirname.c
# FreeBSD's scandir(3) family for libmkfb's struct dirent
# (compat/include/linux/dirent.h).
SRCS+=		scandir.c
SRCS+=		fmtcheck.c
CFLAGS.fmtcheck.c+=	'-D__weak_reference(sym,alias)=' -D__fmtcheck=fmtcheck
.PATH:		${SRCTOP}/lib/libc/string
SRCS+=		strnstr.c
SRCS+=		readpassphrase.c
CFLAGS.readpassphrase.c+=	-I${.CURDIR}/override/compat -D_PASSWORD_LEN=128
.PATH:		${SRCTOP}/lib/libc/stdio
SRCS+=		mktemp.c
CFLAGS.mktemp.c+=	-DO_SHLOCK=0 -DO_EXLOCK=0 -DO_CLOFORK=0
CFLAGS.mktemp.c+=	'-D__warn_references(sym,msg)='
.endif
.PATH:		${SRCTOP}/lib/libc/string
.if ${.MAKE.OS} == "Darwin" || ${.MAKE.OS} == "NetBSD" || \
    ${.MAKE.OS} == "OpenBSD"
SRCS+=		strverscmp.c
.endif
.if ${.MAKE.OS} == "Darwin"
# memrchr(3), for daemon; glibc has it.
SRCS+=		memrchr.c
.endif
SRCS+=		_secure_path.c humanize_number.c login_cap.c login_class.c
CFLAGS.login_class.c+=	-include ${.CURDIR}/override/compat/rlim_signed.h
# getlocalbase(3): LOCALBASE from the environment, or FreeBSD's
# /usr/local; the host has no sysctl user.localbase.
SRCS+=		getlocalbase.c
CFLAGS.getlocalbase.c+=	-DLOCALBASE_CTL_LEN=0
SRCS+=		check_utility_compat.c
# pidfile(3) and flopen(3), for the daemons (cron, daemon, inetd, lpd).
SRCS+=		flopen.c pidfile.c funlinkat.c
# getnetconfigent(3) and rpcb_set(3), for inetd.
SRCS+=		rpcb.c
# realhostname(3), for fingerd and lpd, and FreeBSD's trimdomain(3).
SRCS+=		realhostname.c trimdomain.c
# __ivaliduser_sa(), for lpd.
SRCS+=		ivaliduser.c
# mntopts(3), for fsck_ffs, tunefs and growfs, with nmount(2)
# (compat/nmount.c).
SRCS+=		mntopts.c nmount.c
CFLAGS.trimdomain.c+=	'-D__sym_compat(sym,impl,verid)='

# FreeBSD's uuid(3), from its C library, with uuidgen(2)
# (compat/uuidgen.c).
.PATH:		${SRCTOP}/lib/libc/uuid
SRCS+=		uuidgen.c uuid_compare.c uuid_create.c uuid_create_nil.c \
		uuid_equal.c uuid_from_string.c uuid_hash.c uuid_is_nil.c \
		uuid_stream.c uuid_to_string.c

# FreeBSD's qsort_s(3), from its qsort.c (compat/qsort_s.c).
SRCS+=		qsort_s.c
CFLAGS.qsort_s.c+=	-I${.CURDIR}/override/compat
# FreeBSD's qsort(3), from the same file (compat/qsort.c).
SRCS+=		qsort.c
CFLAGS.qsort.c+=	-I${.CURDIR}/override/compat

# FreeBSD's pwcache(3), as in libegacy, but built for the compatibility
# headers' struct passwd (compat/include/linux/pwd.h).
.PATH:		${SRCTOP}/contrib/libc-pwcache
SRCS+=		pwcache.c

# FreeBSD's fts(3): its private headers are replaced by the ones in
# compat/override/compat, and it is built without blocks (fts_open_b).
.PATH:		${SRCTOP}/lib/libc/gen
SRCS+=		fts.c
.if ${COMPILER_TYPE} == "clang"
CFLAGS.fts.c+=	-fno-blocks
.endif
.endif # ${.MAKE.OS} != "FreeBSD"

.include <bsd.lib.mk>
