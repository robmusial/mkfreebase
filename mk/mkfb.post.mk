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
# mkfreebase: settings read after FreeBSD's bsd.prog.mk or bsd.lib.mk.
# Modelled on FreeBSD's tools/build/mk/Makefile.boot.

# Headers, first to last: the project's compatibility headers for this
# system and for all systems, the stage (FreeBSD headers installed by
# tools/build and FreeBSD's libraries), then FreeBSD's own cross-build
# headers for this system and for all systems.
.if ${.MAKE.OS} == "Linux"
_MKFB_OS=	linux
.elif ${.MAKE.OS} == "Darwin"
_MKFB_OS=	darwin
.elif ${.MAKE.OS} == "FreeBSD"
_MKFB_OS=	freebsd
.elif ${.MAKE.OS} == "NetBSD"
_MKFB_OS=	netbsd
.elif ${.MAKE.OS} == "OpenBSD"
_MKFB_OS=	openbsd
.else
.error Unsupported system: ${.MAKE.OS}
.endif
_MKFB_CB=	${SRCTOP}/tools/build/cross-build/include

# FreeBSD builds without _FORTIFY_SOURCE (bsd.sys.mk, FORTIFY_SOURCE?=
# 0).  Some compilers define it by default (Ubuntu's and Alpine's gcc),
# and macOS's headers take it for 2 when it is not defined.  It turns
# calls such as syslog(3) into the C library's checked functions and
# bypasses a program's own (tcp_wrappers' fakelog.c), and makes
# strlcpy(3) and strlcat(3) macros on macOS, which the declarations
# in libdiff's portability header and lpr's ctlinfo.c do not survive.
.if ${FORTIFY_SOURCE:U0} == 0
CFLAGS+=	-U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0
CXXFLAGS+=	-U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0
.endif

# Per-directory overrides, for configuration headers that FreeBSD
# generated for itself (lib/libxo/libxo/xo_config.h): they come before
# the directory's own include path.
# The compatibility library's own directory is outside SRCTOP; its
# overrides are in compat/override/compat.
.if !empty(RELDIR)
_MKFB_RELDIR=	${RELDIR}
.else
_MKFB_RELDIR=	${.CURDIR:S,^${MKFB_TOP}/,,}
.endif
# They go into STATIC_CFLAGS, which share/mk's compile rule puts
# before CFLAGS (bsd.suffixes.mk) and which FreeBSD's own make files
# leave unset.  Prepending to CFLAGS with := would expand CFLAGS here,
# and with it share/mk's per-target parts (-MD for the dependency
# files, per-file warning flags) while .TARGET is still empty.
# On FreeBSD the configuration headers are right as they are; only
# the overrides that put files below the install root apply there.
_MKFB_ROOT_OVERRIDES=	usr.bin/stdbuf
.if exists(${MKFB_TOP}/compat/override/${_MKFB_RELDIR}) && \
    (${_MKFB_OS} != "freebsd" || ${_MKFB_ROOT_OVERRIDES:M${_MKFB_RELDIR}} != "")
STATIC_CFLAGS+=	-I${MKFB_TOP}/compat/override/${_MKFB_RELDIR}
.elif defined(_LIBARCHIVEDIR) && ${_MKFB_OS} != "freebsd"
# The programs and tests that include lib/libarchive/Makefile.inc
# (tar, cpio, unzip, bsdcat) read libarchive's configuration header
# as the library does.
STATIC_CFLAGS+=	-I${MKFB_TOP}/compat/override/lib/libarchive
.endif

# libstdbuf is loaded into other programs and is not linked with
# libmkfb, so it leaves out <stdio.h>'s reference to
# compat/stdout_fbf.c.
.if ${_MKFB_RELDIR} == "lib/libstdbuf"
CFLAGS+=	-D_MKFB_STDOUT_FBF_REF
.endif

# A directory with patches (patches/${RELDIR}) builds the patched files
# from its object directory; their own headers stay in .CURDIR, or in
# the source directory on .PATH that the patched file comes from
# (contrib/telnet/telnet), whose headers it includes with quotes.
# .CURDIR comes before the other directories on .PATH, as it does for
# an unpatched file: w(1) has an extern.h of its own and ps(1)'s
# directory on its .PATH.
# mkimg(1) has an endian.h of its own, which it includes with quotes;
# with -I it would be the <endian.h> of the host's headers as well
# (glibc's <sys/types.h> includes one).
.if exists(${MKFB_TOP}/patches/${RELDIR})
.if ${_MKFB_RELDIR} != "usr.bin/mkimg"
CFLAGS+=	-I${.CURDIR}
.endif
CFLAGS+=	-iquote ${.OBJDIR}
CFLAGS+=	-iquote ${.CURDIR}
.for _d in ${.PATH:M/*:N${.CURDIR}:N${.OBJDIR}}
CFLAGS+=	-iquote ${_d}
.endfor
.endif

# OpenSSH (secure/): FreeBSD's config.h, patched to include
# mkfb_openssh.h, which turns off what the host lacks.
# fstyp: its Makefile puts FreeBSD's kernel tree ahead of the host's
# headers, for the structures of the file systems it recognizes; the
# compatibility headers give those (compat/include/common/fs and
# others) instead.  On FreeBSD the kernel tree is the host's own, and
# fstyp is built as FreeBSD builds it.
.if ${_MKFB_RELDIR} == "usr.sbin/fstyp"
.if ${_MKFB_OS} != "freebsd"
.for _s in ${SRCS}
CFLAGS.${_s}:=	${CFLAGS.${_s}:N-I${SRCTOP}/sys}
.endfor
.else
MKFB_ALLOW_SYS=
.endif
.endif

# FreeBSD's libbsm: OpenBSM's configure tests glibc's and NetBSD's
# names for the members of struct ipc_perm (contrib/openbsm/config/
# config.h has FreeBSD's answers, which are OpenBSD's too).
.if ${_MKFB_RELDIR} == "lib/libbsm" && ${.MAKE.OS} == "Linux"
CFLAGS+=	-DHAVE_IPC_PERM___KEY -DHAVE_IPC_PERM___SEQ
.elif ${_MKFB_RELDIR} == "lib/libbsm" && ${.MAKE.OS} == "NetBSD"
CFLAGS+=	-DHAVE_IPC_PERM__KEY -DHAVE_IPC_PERM__SEQ
.endif

# OpenSSH's own files (pathnames.h) are below the install root: its
# configuration and host keys (etc/ssh), the programs it runs, and
# sshd's pid file (mkfb_openssh.h) and privilege separation directory.
.if ${_MKFB_RELDIR:Msecure/*}
CFLAGS+=	-I${MKFB_TOP}/compat/override/crypto/openssh
.if ${MK_PAM} == "no"
CFLAGS+=	-DMKFB_WITHOUT_PAM
.endif
CFLAGS+=	-DSSHDIR='"${MKFB_ROOT}/etc/ssh"'
CFLAGS+=	-D_PATH_SSH_PROGRAM='"${MKFB_ROOT}/usr/bin/ssh"'
.for _p _f in SSHD_SESSION sshd-session SSHD_AUTH sshd-auth \
    SSH_KEY_SIGN ssh-keysign SSH_PKCS11_HELPER ssh-pkcs11-helper \
    SSH_SK_HELPER ssh-sk-helper SFTP_SERVER sftp-server
CFLAGS+=	-D_PATH_${_p}='"${MKFB_ROOT}/usr/libexec/${_f}"'
.endfor
CFLAGS+=	-D_PATH_PRIVSEP_CHROOT_DIR='"${MKFB_ROOT}/var/empty"'
.endif

# FreeBSD's tools/build (libegacy) is built as FreeBSD builds it, with
# its cross-build headers only: it comes before the feature tests and
# the compatibility library, and its functions use the host's types.
# So is a shared library (mk/bsd.lib.mk): it is loaded into the host's
# programs, where only the host's C library is, not libmkfb's
# functions that the compatibility headers rename calls to.
# On FreeBSD only the install root's headers (compat/include/root) are
# added: the host has everything the others emulate.
.if ${_MKFB_RELDIR} != "tools/build" && !defined(_MKFB_SHARED)
.if ${_MKFB_OS} == "freebsd"
CFLAGS+=	-I${MKFB_TOP}/compat/include/root
.else
CFLAGS+=	-I${MKFB_TOP}/compat/include/${_MKFB_OS} \
		-I${MKFB_TOP}/compat/include/root \
		-I${MKFB_TOP}/compat/include/common
.endif
.endif
CFLAGS+=	-I${MKFB_STAGE}/usr/include
.if ${_MKFB_OS} == "linux"
CFLAGS+=	-I${_MKFB_CB}/linux -D_GNU_SOURCE=1
# FreeBSD's wint_t is signed (int), glibc's unsigned int, and FreeBSD's
# code compares wint_t values with negative constants: the regex
# engine's NONCHAR(c), (c) <= OUT with OUT below 0, took every
# character for a non-character, so that no bracket expression
# matched.  glibc takes the type from the compiler's __WINT_TYPE__;
# C compilations get FreeBSD's type and limits.  Size and calling
# convention are the same, so calls into glibc are unaffected.
# musl declares its own unsigned type unless __DEFINED_wint_t is set;
# compat/override/compat/wint.h then gives FreeBSD's.
# STATIC_CFLAGS is in the C compile rule only: in C++ the type is
# part of mangled names, and CXXFLAGS derives from CFLAGS.
STATIC_CFLAGS+=	-U__WINT_TYPE__ -D__WINT_TYPE__=int \
		-U__WINT_MAX__ -D__WINT_MAX__=__INT_MAX__ \
		-U__WINT_MIN__ '-D__WINT_MIN__=(-__INT_MAX__-1)' \
		-D__DEFINED_wint_t \
		-include ${MKFB_TOP}/compat/override/compat/wint.h
.elif ${_MKFB_OS} == "darwin"
CFLAGS+=	-I${_MKFB_CB}/mac -D_DARWIN_C_SOURCE=1
# FreeBSD has the IPv6 API of RFC 3542 (IPV6_RECVPKTINFO for inetd,
# IPV6_RTHDR for telnet); macOS declares it only when asked.
CFLAGS+=	-D__APPLE_USE_RFC_3542
.elif ${_MKFB_OS} == "netbsd"
# NetBSD's <term.h> declares X/Open's tparm(3) with ten arguments
# unless TPARM_VARARGS is defined; ncurses', which FreeBSD's programs
# are written for, is variadic.
CFLAGS+=	-D_NETBSD_SOURCE=1 -DTPARM_VARARGS
.elif ${_MKFB_OS} == "openbsd"
CFLAGS+=	-D_BSD_SOURCE=1
.endif
# FreeBSD's cross-build headers are for the hosts that are not FreeBSD
# (tools/build/mk/Makefile.boot).  FreeBSD has them for Linux and macOS
# only; for the other systems the project's (compat/cross-build/<os>)
# come after the common ones, so that they can adjust the host's
# headers that those include next.  A system's "first" directory comes
# before the common ones, for a header of theirs that must not be read
# there (compat/cross-build/openbsd/first/sys/limits.h).
.if ${_MKFB_OS} != "freebsd"
.if exists(${MKFB_TOP}/compat/cross-build/${_MKFB_OS}/first)
CFLAGS+=	-I${MKFB_TOP}/compat/cross-build/${_MKFB_OS}/first
.endif
CFLAGS+=	-I${_MKFB_CB}/common
.if exists(${MKFB_TOP}/compat/cross-build/${_MKFB_OS})
CFLAGS+=	-I${MKFB_TOP}/compat/cross-build/${_MKFB_OS}
.endif
.endif
# FreeBSD's bootstrap defines HAVE_NBTOOL_CONFIG_H for everything; only
# the sources taken from NetBSD read it (mtree, libnetbsd, makefs), so
# it is defined for those directories only (decided 2026-12-19).
# On FreeBSD, where these sources are at home, it is not defined.
_MKFB_NBTOOL_DIRS=	lib/libnetbsd usr.sbin/makefs usr.sbin/nmtree tools/build
.if ${_MKFB_NBTOOL_DIRS:M${_MKFB_RELDIR}} != "" && ${_MKFB_OS} != "freebsd"
CFLAGS+=	-DHAVE_NBTOOL_CONFIG_H=1
.endif

# libcasper needs FreeBSD's kernel.  FreeBSD 15.2 no longer has a
# WITHOUT_CASPER option, but its headers keep the code path without
# Casper (lib/libcasper/libcasper/libcasper.h and the services'
# headers, with inline fallbacks) for builds where WITH_CASPER is not
# defined.  Undefine it after the program's own -DWITH_CASPER; the
# programs then behave the same, without the sandbox.
CFLAGS+=	-UWITH_CASPER -UHAVE_CASPER
CFLAGS+=	-DMKFB_ROOT=\"${MKFB_ROOT}\"
CXXFLAGS+=	${CFLAGS:M-[ID]*:N-Werror*}

# NetBSD's mtree (contrib/mtree, built as usr.sbin/nmtree) and mandoc
# (contrib/mandoc/config.h, included in quotes) declare their fts(3)
# comparison function for the host's fts unless built on FreeBSD;
# libmkfb has FreeBSD's fts, whose function type adds a const.  The
# two types have the same representation.
.if ${_MKFB_RELDIR} == "usr.sbin/nmtree" || ${_MKFB_RELDIR} == "usr.bin/mandoc"
CFLAGS+=	-Wno-error=incompatible-pointer-types
.endif

# The directories that use FreeBSD's libregex get its names for the
# regex(3) functions (compat/include/common/regex.h).
.if ${_MKFB_RELDIR} == "lib/libregex" || ${LIBADD:U:Mregex} != ""
CFLAGS+=	-DMKFB_LIBREGEX
.endif
.if ${_MKFB_RELDIR} == "lib/libregex" && ${_MKFB_OS} != "freebsd"
CFLAGS.regcomp.c+=	-include ${MKFB_TOP}/compat/override/compat/runelocale.h
.endif

# install(1) reads from_sb.st_flags uninitialized when the source is
# "-" or /dev/stdin (usr.bin/xinstall/xinstall.c, install(): from_sb
# is filled only for named files) and passes it to fchflags(2).  On
# FreeBSD the stack happens to hold zero there, so the file gets no
# flags; on macOS it got uchg.  Zeroing local variables gives
# FreeBSD's behaviour without a patch.  A FreeBSD bug, to be reported
# when the owner decides.
.if ${_MKFB_RELDIR} == "usr.bin/xinstall"
CFLAGS+=	-ftrivial-auto-var-init=zero
.endif

# GNU diff3 runs FreeBSD's diff(1), which is in the install root; its
# Makefile names /usr/bin/diff on the command line.  The later
# definition wins; with the root / the path is FreeBSD's again.
.if ${_MKFB_RELDIR} == "gnu/usr.bin/diff3"
CFLAGS+=	-UDEFAULT_DIFF_PROGRAM \
		-DDEFAULT_DIFF_PROGRAM=\"${MKFB_ROOT}/usr/bin/diff\"
.endif

# perror(1) takes a FreeBSD error number, not the host's
# (compat/override/compat/perror_errnum.h).
.if ${_MKFB_RELDIR} == "usr.bin/perror" && ${_MKFB_OS} != "freebsd"
CFLAGS+=	-include ${MKFB_TOP}/compat/override/compat/perror_errnum.h
.endif

# calendar(1) opens its working directory with O_DIRECTORY | O_PATH,
# to read calendar files from it with openat(2).  macOS, NetBSD and
# OpenBSD have no O_PATH; their O_SEARCH (on OpenBSD,
# compat/include/openbsd/fcntl.h's) opens a directory for the same
# use.  Not defined for every program: others test O_PATH and use it
# on regular files.
.if ${_MKFB_RELDIR} == "usr.bin/calendar" && \
    (${.MAKE.OS} == "Darwin" || ${.MAKE.OS} == "NetBSD" || \
    ${.MAKE.OS} == "OpenBSD")
CFLAGS+=	-DO_PATH=O_SEARCH
.endif

# diff.c calls pledge(2) on OpenBSD with the promise "tmppath", which
# OpenBSD has since removed, so the call fails; diff runs without it,
# as on FreeBSD (compat/include/openbsd/unistd.h).
.if ${_MKFB_RELDIR} == "usr.bin/diff" && ${.MAKE.OS} == "OpenBSD"
CFLAGS+=	-DMKFB_NO_PLEDGE
.endif

# bspatch calls cap_enter(2) itself and exits when it fails, which it
# does on every host without Capsicum; FreeBSD's other programs go
# through caph_enter(), which allows ENOSYS.  bspatch.c's own
# WITHOUT_CAPSICUM leaves the sandbox out.
.if ${_MKFB_RELDIR} == "usr.bin/bsdiff/bspatch"
CFLAGS+=	-DWITHOUT_CAPSICUM
.endif

# nc sets IPsec policies (-e, -E) through FreeBSD's libipsec and the
# kernel's PF_KEY interface, which the hosts lack; it is built as
# without IPsec (groups/nettools).
# libblocklist is NetBSD's portable blocklist library; its config.h
# includes the portability header port.h only on FreeBSD, which has
# no vsyslog_r(3) either; NetBSD and OpenBSD have it.  Linux's socket
# addresses have no sa_len.
.if ${_MKFB_RELDIR} == "lib/libblocklist" && \
    (${_MKFB_OS} == "linux" || ${_MKFB_OS} == "darwin")
CFLAGS+=	-include ${SRCTOP}/contrib/blocklist/port/port.h
.if ${_MKFB_OS} == "linux"
CFLAGS+=	-UHAVE_STRUCT_SOCKADDR_SA_LEN
.endif
.endif

# newsyslog reads glob(3)'s gl_matchc, which glibc's glob_t lacks.
.if ${_MKFB_RELDIR} == "usr.sbin/newsyslog" && ${_MKFB_OS} == "linux"
CFLAGS+=	-include ${MKFB_TOP}/compat/override/compat/newsyslog_glob.h
.endif

# xargs on musl: fork(2) for vfork(2) (the header says why).
.if ${_MKFB_RELDIR} == "usr.bin/xargs" && ${_MKFB_OS} == "linux"
CFLAGS+=	-include ${MKFB_TOP}/compat/override/compat/xargs_vfork.h
.endif

# cron's spool, which libcron, cron and crontab read; pathnames.h
# lets the build define it.
.if ${_MKFB_RELDIR:Musr.sbin/cron/*}
CFLAGS+=	-DCRONDIR=\"${MKFB_ROOT}/var/cron\"
.endif

# mailwrapper installs dma's mailer.conf (CONFS, by its path in the
# source tree), which names dma by its absolute path; the patched copy
# (patches/usr.sbin/mailwrapper/mailer.conf.patch) is found on .PATH.
.if ${_MKFB_RELDIR} == "usr.sbin/mailwrapper"
.PATH: ${SRCTOP}/libexec/dma/dmagent
CONFS=		mailer.conf
.endif

# OpenPAM's openpam_ttyconv(3) is Linux-PAM's misc_conv(3), in
# libpam_misc (compat/include/linux/security/openpam.h).
.if ${_MKFB_OS} == "linux" && (${_MKFB_RELDIR} == "usr.bin/lock" || \
    ${_MKFB_RELDIR} == "usr.bin/login" || \
    ${_MKFB_RELDIR} == "usr.bin/passwd" || ${_MKFB_RELDIR} == "usr.bin/su")
LDADD+=		-lpam_misc
.endif

# at(1) and atrun(8) keep FreeBSD's code under __FreeBSD__ (the
# sendmail(8) call, setlocale(3), the number of CPUs for the load
# limit); the code for other systems is for older systems.  Their
# spool directories, from usr.bin/at/Makefile.inc, are below the
# install root.
.if ${_MKFB_RELDIR} == "usr.bin/at" || ${_MKFB_RELDIR} == "libexec/atrun"
CFLAGS+=	-D__FreeBSD__=15
ATSPOOL_DIR=	${MKFB_ROOT}/var/at/spool
ATJOB_DIR=	${MKFB_ROOT}/var/at/jobs
PERM_PATH=	${MKFB_ROOT}/var/at
.endif

# The lpr programs include common_source's pathnames.h, which is
# patched (patches/usr.sbin/lpr/common_source); its patched copy is in
# common_source's object directory, which comes first: in
# STATIC_CFLAGS, as the overrides above, and not by expanding CFLAGS
# here, which loses share/mk's -MD and with it the dependency files
# that the notices and the release manifest are made from.
.if ${_MKFB_RELDIR:Musr.sbin/lpr/*} && ${_MKFB_RELDIR} != "usr.sbin/lpr/common_source"
STATIC_CFLAGS:=	-I${.OBJDIR:H}/common_source ${STATIC_CFLAGS}
.endif
# printjob.c has a static function named sendfile, which conflicts
# with the sendfile(2) that macOS's <sys/socket.h> declares; the
# header renames printjob.c's function after the host's declaration.
.if ${_MKFB_RELDIR} == "usr.sbin/lpr/lpd" && ${_MKFB_OS} == "darwin"
CFLAGS.printjob.c+=	-include ${MKFB_TOP}/compat/override/compat/lpd_sendfile.h
.endif

.if ${_MKFB_RELDIR} == "usr.sbin/inetd"
# As nc: no IPsec policy support off FreeBSD.
CFLAGS+=	-UIPSEC
.endif

.if ${_MKFB_RELDIR} == "usr.bin/nc"
CFLAGS+=	-UIPSEC
CFLAGS+=	-include ${MKFB_TOP}/compat/override/compat/nc_tcp.h
.endif

# dma: its configuration (/etc/dma) and its helper dma-mbox-create
# (/usr/libexec) below the install root; Makefile.inc sets both on
# the command line.  The aliases file and the spool are in dma.c
# (patches/libexec/dma/dmagent).
.if ${_MKFB_RELDIR:Mlibexec/dma/*}
CFLAGS+=	-UCONF_PATH -DCONF_PATH='"${MKFB_ROOT}/etc/dma"'
CFLAGS+=	-ULIBEXEC_PATH -DLIBEXEC_PATH='"${MKFB_ROOT}/usr/libexec"'
.endif

# telnet: as nc, no IPsec policy support off FreeBSD.  SRA
# authentication (sra.c) checks passwords with PAM; on a host without
# PAM's headers it is left out, as FreeBSD's options would leave out
# the code that needs a missing library.
.if ${_MKFB_RELDIR} == "usr.bin/telnet"
CFLAGS+=	-UIPSEC
.endif
.if ${_MKFB_RELDIR} == "lib/libtelnet" || ${_MKFB_RELDIR} == "usr.bin/telnet"
.if ${MK_PAM} == "no"
SRCS:=		${SRCS:Nsra.c}
CFLAGS+=	-USRA
.endif
.endif

# OpenSSL's libraries for the programs that link the static libfetch
# (mk/mkfb.libs.mk), unless the host has no OpenSSL (WITHOUT_OPENSSL).
.if ${MK_OPENSSL:Uyes} != "no"
_MKFB_LDADD_SSL=	-lssl -lcrypto
.endif

# libfetch on Linux and NetBSD: FreeBSD's fpos_t is an integer and
# glibc's and NetBSD's a structure (compat/override/compat/fpos_off.h);
# NetBSD's funopen(3) takes the seek function with off_t.  Linux and
# OpenBSD have no SO_NOSIGPIPE.  The option is set with its result ignored, so a
# value that Linux refuses leaves the socket as it is: a connection
# that the server closes during a write raises SIGPIPE, where on
# FreeBSD the write fails with EPIPE.
.if ${_MKFB_RELDIR} == "lib/libfetch" && ${_MKFB_OS} == "linux"
CFLAGS+=	-include ${MKFB_TOP}/compat/override/compat/fpos_off.h \
		-DSO_NOSIGPIPE=-1
.elif ${_MKFB_RELDIR} == "lib/libfetch" && ${_MKFB_OS} == "netbsd"
CFLAGS+=	-include ${MKFB_TOP}/compat/override/compat/fpos_off.h
.elif ${_MKFB_RELDIR} == "lib/libfetch" && ${_MKFB_OS} == "openbsd"
CFLAGS+=	-DSO_NOSIGPIPE=-1
.endif

# getaddrinfo's table of FreeBSD's address families
# (compat/override/compat/getaddrinfo_af.h).
.if ${_MKFB_RELDIR} == "usr.bin/getaddrinfo"
CFLAGS+=	-include ${MKFB_TOP}/compat/override/compat/getaddrinfo_af.h \
		-Wno-override-init -Wno-initializer-overrides
.endif

# fetch's variable once_flag and C23's type of that name
# (compat/override/compat/fetch_once.h).
.if ${_MKFB_RELDIR} == "usr.bin/fetch" && ${_MKFB_OS} == "linux"
CFLAGS+=	-include ${MKFB_TOP}/compat/override/compat/fetch_once.h
.endif

# tnftp's struct option and getopt_long(3)'s
# (compat/override/compat/tnftp_option.h).
.if ${_MKFB_RELDIR} == "usr.bin/ftp"
CFLAGS+=	-include ${MKFB_TOP}/compat/override/compat/tnftp_option.h
.endif

# tip has functions send() and sendfile() of its own, which macOS's
# <sys/socket.h> declares with other arguments
# (compat/override/compat/tip_socket.h).
.if ${_MKFB_RELDIR:Musr.bin/tip*} != "" && ${_MKFB_OS} == "darwin"
CFLAGS+=	-include ${MKFB_TOP}/compat/override/compat/tip_socket.h
.endif

# tip(1)'s two processes signal each other with SIGEMT, which Linux
# does not have (it is MIPS's and others'); SIGUSR1, which tip does
# not use, stands in for it.
# Their modem dialers raise and drop DTR with FreeBSD's TIOCSDTR and
# TIOCCDTR (compat/override/compat/tip_dtr.h).
.if ${_MKFB_RELDIR:Musr.bin/tip*} != "" && ${_MKFB_OS} == "linux"
CFLAGS+=	-DSIGEMT=SIGUSR1
CFLAGS+=	-include ${MKFB_TOP}/compat/override/compat/tip_dtr.h
.endif

# Catch functions the compatibility library lacks at compile time, not
# as implicit declarations.
CFLAGS+=	-Werror=implicit-function-declaration -Werror=implicit-int \
		-Werror=return-type
CWARNFLAGS+=	-Wno-system-headers
CWARNFLAGS.clang+=-Wno-typedef-redefinition
CFLAGS.gcc+=	-Wno-unused-result

# libegacy calls functions that NetBSD and OpenBSD lack and libmkfb
# has (secure_getenv(3)); libmkfb is named again after it.
_MKFB_LIBS=	-lmkfb -legacy
.if ${_MKFB_OS} == "netbsd" || ${_MKFB_OS} == "openbsd"
_MKFB_LIBS+=	-lmkfb
.endif
.if defined(PROG) || defined(PROG_CXX) || defined(PROGS) || defined(PROGS_CXX)
LDFLAGS+=	-L${MKFB_STAGE}/usr/lib
LDADD+=		${_MKFB_LIBS} ${MKFB_LDADD}
.if ${_MKFB_OS} == "linux"
LDADD+=		-lresolv -pthread
.elif ${_MKFB_OS} == "darwin"
# macOS keeps iconv(3), which FreeBSD's C library has, in libiconv
# (calendar).
LDADD+=		-lresolv -liconv
.elif ${_MKFB_OS} == "freebsd"
# On the other hosts libmkfb has the part of libutil that FreeBSD's
# static libraries in the stage call (libxo's humanize_number(3)); on
# FreeBSD it is the host's libutil.
LDADD+=		-lutil
.elif ${_MKFB_OS} == "netbsd" || ${_MKFB_OS} == "openbsd"
# NetBSD's and OpenBSD's libutil have openpty(3) and the other
# functions that FreeBSD's libutil.h declares from them.
LDADD+=		-lutil -pthread
.endif
# OpenBSD's base system has no iconv(3); the libiconv package has it
# below /usr/local (compat/include/openbsd/iconv.h).  Only the
# programs that call it (csh, vi, calendar, fstyp) depend on the
# library.
.if ${_MKFB_OS} == "openbsd" && exists(/usr/local/include/iconv.h)
LDADD+=		-L/usr/local/lib -Wl,--as-needed -liconv -Wl,--no-as-needed
.endif
DPADD+=		${MKFB_STAGE}/usr/lib/libmkfb.a ${MKFB_STAGE}/usr/lib/libegacy.a
# Helper programs that a directory builds and runs during its build
# (sh's mknodes and mksyntax) are linked by sys.mk's .c rule, which
# takes LDLIBS; they see the same headers, so they need the same
# libraries.
LDLIBS+=	${_MKFB_LIBS}
.elif !defined(LIB) && !defined(SHLIB_NAME) && \
    ${_MKFB_RELDIR} != "tools/build" && !defined(_MKFB_SHARED)
# The same for a directory without a program that builds a helper
# (vi's catalog runs dump to collect its messages).
LDFLAGS+=	-L${MKFB_STAGE}/usr/lib
LDLIBS+=	${_MKFB_LIBS}
.endif

# csh builds gethost with ${HOST_CC} and no libraries.
.if ${_MKFB_RELDIR} == "bin/csh"
HOST_CC=	sh ${MKFB_TOP}/mk/hostcc.sh ${CC}
.endif
# ncurses' tinfo builds make_keys and make_hash with ${CC} and
# ${CFLAGS} and no libraries, and runs them to make its tables.
.if ${_MKFB_RELDIR} == "lib/ncurses/tinfo"
CC:=		sh ${MKFB_TOP}/mk/hostcc.sh ${CC}
.endif

# libmagic builds mkmagic, which compiles the magic database, from its
# own sources with ${CFLAGS}, ${LDFLAGS} and ${LDADD}: it needs the
# libraries a program has.
.if ${_MKFB_RELDIR} == "lib/libmagic"
LDFLAGS+=	-L${MKFB_STAGE}/usr/lib
LDADD+=		${_MKFB_LIBS}
# mkmagic is compiled by ${HOST_CC} with ${CFLAGS} alone, without the
# override's directory in ${STATIC_CFLAGS}; it reads the same
# config.h.  The directory is given to the compiler's name: expanding
# CFLAGS here would lose share/mk's -MD (see the overrides above).
HOST_CC+=	-I${MKFB_TOP}/compat/override/lib/libmagic
.endif

# tftp's read_init() has the name of a function in libedit's read.c.
# FreeBSD links libedit as a shared library, where the program's own
# definition wins; the static libedit that build.sh stages where the
# host has none collides with it.  The name is changed in tftp's
# objects only.
.if ${_MKFB_RELDIR} == "usr.bin/tftp"
CFLAGS+=	-Dread_init=mkfb_tftp_read_init
.endif

# FreeBSD's make finds its system makefiles (sys.mk and the rest) in
# .../share/mk, then /usr/share/mk (usr.bin/bmake/Makefile.inc); the
# second is below the install root, where share/mk installs them.
.if ${_MKFB_RELDIR} == "usr.bin/bmake"
CFLAGS+=	-U_PATH_DEFSYSPATH \
		-D_PATH_DEFSYSPATH=\".../share/mk:${MKFB_ROOT}/usr/share/mk\"
.endif

# libmagic reads its database, /usr/share/misc/magic (MAGICPATH in
# lib/libmagic/Makefile), which is installed below the install root.
.if ${_MKFB_RELDIR} == "lib/libmagic"
CFLAGS+=	-UMAGIC -DMAGIC=\"${MKFB_ROOT}/usr/share/misc/magic\"
.endif

# tcp_wrappers reads its access tables, /etc/hosts.allow and
# /etc/hosts.deny, which lib/libwrap/Makefile names; they are below
# the install root, where libwrap installs hosts.allow.
.if ${_MKFB_RELDIR} == "lib/libwrap"
CFLAGS+=	-UHOSTS_ALLOW -DHOSTS_ALLOW=\"${MKFB_ROOT}/etc/hosts.allow\" \
		-UHOSTS_DENY -DHOSTS_DENY=\"${MKFB_ROOT}/etc/hosts.deny\"
CFLAGS+=	-include ${MKFB_TOP}/compat/override/compat/wrap_option.h
.endif

# tcpdchk and tcpdmatch on macOS: their syslog(3) has the symbol name
# that libwrap calls (compat/override/compat/fakelog_syslog.h).
.if (${_MKFB_RELDIR} == "usr.sbin/tcpdchk" || \
    ${_MKFB_RELDIR} == "usr.sbin/tcpdmatch") && ${_MKFB_OS} == "darwin"
CFLAGS.fakelog.c+=	-include ${MKFB_TOP}/compat/override/compat/fakelog_syslog.h
.endif

# tcpd names the same tables in its messages, and runs a daemon named
# without a directory from REAL_DAEMON_DIR, FreeBSD's /usr/libexec,
# which is below the install root.
.if ${_MKFB_RELDIR} == "libexec/tcpd"
CFLAGS+=	-UHOSTS_ALLOW -DHOSTS_ALLOW=\"${MKFB_ROOT}/etc/hosts.allow\" \
		-UHOSTS_DENY -DHOSTS_DENY=\"${MKFB_ROOT}/etc/hosts.deny\" \
		-UREAL_DAEMON_DIR \
		-DREAL_DAEMON_DIR=\"${MKFB_ROOT}${LIBEXECDIR}\"
.endif

# A shared library on macOS: FreeBSD's bsd.lib.mk links it with GNU
# ld's options (-soname, --fatal-warnings, --warn-shared-textrel),
# which Apple's linker does not take; mk/darwin-shlib-ld.sh gives it
# Apple's equivalents.  _LD is read when the rule runs, so setting it
# here, after bsd.lib.mk, is enough.
# install -s runs strip(1), and Apple's strip refuses a dynamic library
# without -x; the link already leaves the local symbols out (-Wl,-x),
# so the library is installed as linked.
.if defined(_MKFB_SHARED) && ${_MKFB_OS} == "darwin"
_LD:=		sh ${MKFB_TOP}/mk/darwin-shlib-ld.sh ${_LD}
STRIP=
.endif

# The host's archiver, not one for another target that may come first
# in PATH.
AR:=		/usr/bin/ar
RANLIB:=	/usr/bin/ranlib
NM:=		/usr/bin/nm
.if ${_MKFB_OS} == "darwin"
ARFLAGS:=	-crs
RANLIBFLAGS:=
.endif

UPDATE_DEPENDFILE=	no

# Installed programs must not be built against FreeBSD's kernel or libc
# headers; FreeBSD's Makefile.boot has the same rule for bootstrap
# tools.  What a program needs from there goes in the compatibility
# headers.
.if !make(obj) && !defined(MKFB_ALLOW_SYS)
.if !empty(CFLAGS:M*${SRCTOP}/sys) || !empty(CFLAGS:M*${SRCTOP}/include)
.error ${.CURDIR}: CFLAGS names $${SRCTOP}/sys or $${SRCTOP}/include
.endif
.endif

# Directories that share/mk creates for a group of files (bsd.dirs.mk:
# CONFSDIR and others) get the owner root and the group wheel, which
# FreeBSD names there without regard to INSTALL_AS_USER.  The recipes
# read the owner when they run, so the defaults are mapped here as
# the other owners are (mkfb.pre.mk): the user without root, group 0
# for wheel on Linux.  An owner a Makefile sets itself is kept.
.for _d in ${DIRS:O:u}
.if ${${_d}_OWN:U} == "root"
${_d}_OWN=	${SHAREOWN}
.endif
.if ${${_d}_GRP:U} == "wheel"
${_d}_GRP=	${SHAREGRP}
.endif
.endfor

# bsd.init.mk gives the user's ownership (INSTALL_AS_USER) to the
# default owners (BIN, CONF, SHARE and the rest), not to an owner a
# Makefile names for a group of files: dump installs dumpdates
# (CONFS) with the group operator, which a user cannot set, and
# dma's dmagent its configuration with the group mail.  Those get the
# user's ownership too.  As root they are kept, except that Linux has
# no group operator; its group 0 stands for it, as for wheel.  A
# METALOG (build.sh -U) records FreeBSD's owners.
.for _g in ${CONFGROUPS:U} ${FILESGROUPS:U}
.if ${MK_INSTALL_AS_USER} != "no" && defined(_uid) && ${_uid} != 0
${_g}OWN=	${_uid}
${_g}GRP=	${_gid}
.elif ${.MAKE.OS} == "Linux" && !defined(NO_ROOT) && \
    ${${_g}GRP:U} == "operator"
${_g}GRP=	0
.endif
.endfor
