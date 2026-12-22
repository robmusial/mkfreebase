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
# The feature tests, read by compat/configure.sh.  Each line records
# one fact about the target system.

check MKFB_HAVE_STRUCT_STAT_ST_BIRTHTIM compile '#include <sys/stat.h>
int f(struct stat *s) { return s->st_birthtim.tv_sec; }'
check MKFB_HAVE_STRUCT_DIRENT_D_NAMLEN compile '#include <dirent.h>
int f(struct dirent *d) { return d->d_namlen; }'
check MKFB_HAVE_SIGINFO compile '#include <signal.h>
int x = SIGINFO;'
check MKFB_HAVE_STRUCT_SOCKADDR_UN_SUN_LEN compile '#include <sys/un.h>
int f(struct sockaddr_un *s) { return s->sun_len; }'
# Declared, as libxo's HAVE_DECL___ISTHREADED means; NetBSD's C
# library has the variable but no header declares it.
check MKFB_HAVE___ISTHREADED link '#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
int main(void) { return __isthreaded; }'
check MKFB_HAVE_DLFUNC link '#include <dlfcn.h>
int main(void) { return dlfunc(0, "x") != 0; }'
check MKFB_HAVE_SIG2STR link '#include <signal.h>
int main(void) { char b[SIG2STR_MAX]; return sig2str(1, b); }'
check MKFB_HAVE_NEXTWCTYPE link '#include <wctype.h>
int main(void) { return nextwctype(0, wctype("alpha")) == 0; }'
check MKFB_HAVE_D_MD_ORDER compile '#include <langinfo.h>
int x = D_MD_ORDER;'
check MKFB_HAVE_GETBSIZE link '#include <stdlib.h>
int main(void) { int h; long b; return getbsize(&h, &b) == 0; }'
check MKFB_HAVE_DEVNAME link '#include <sys/stat.h>
#include <stdlib.h>
int main(void) { return devname(0, S_IFCHR) == 0; }'
check MKFB_HAVE_FDEVNAME_R link '#include <stdlib.h>
int main(void) { char b[8]; return fdevname_r(0, b, 8) == 0; }'
check MKFB_HAVE_COPY_FILE_RANGE link '#define _GNU_SOURCE 1
#include <unistd.h>
int main(void) { return copy_file_range(0, 0, 1, 0, 1, 0); }'
check MKFB_HAVE_LPATHCONF link '#include <unistd.h>
int main(void) { return lpathconf("/", _PC_NAME_MAX) < 0; }'
check MKFB_HAVE_GETOSRELDATE link 'int getosreldate(void);
int main(void) { return getosreldate(); }'
check MKFB_HAVE_ISWRUNE link '#include <wctype.h>
int main(void) { return iswrune(65); }'
check MKFB_HAVE_SETUTXDB link '#include <utmpx.h>
int main(void) { return setutxdb(0, 0); }'
check MKFB_HAVE_GETPWENT_R link '#define _GNU_SOURCE 1
#include <pwd.h>
int main(void) { struct passwd p, *r; char b[1024];
return getpwent_r(&p, b, sizeof(b), &r); }'
check MKFB_HAVE_INNETGR link '#include <netdb.h>
int main(void) { return innetgr("g", "h", 0, 0); }'
check MKFB_HAVE_SIGSETMASK link '#include <signal.h>
int main(void) { return sigsetmask(sigblock(0)); }'
check MKFB_HAVE_RPMATCH link '#include <stdlib.h>
int main(void) { return rpmatch("y"); }'
check MKFB_HAVE_STRPTIME_L link '#define _GNU_SOURCE 1
#include <locale.h>
#include <time.h>
int main(void) { struct tm t;
return strptime_l("1", "%d", &t, (locale_t)0) == 0; }'
check MKFB_HAVE_DADDR_T compile '#include <sys/types.h>
daddr_t d;'
check MKFB_HAVE___VA_COPY compile '#include <stdarg.h>
#ifndef __va_copy
#error no __va_copy
#endif'
check MKFB_HAVE_FSTAB_H compile '#include <fstab.h>'
check MKFB_HAVE_TTYENT_H compile '#include <ttyent.h>'
check MKFB_HAVE_GETRPCBYNAME link '#include <netdb.h>
int main(void) { return getrpcbyname("x") != 0; }'
check MKFB_HAVE_RRESVPORT_AF link '#define _GNU_SOURCE 1
#include <netdb.h>
#include <sys/socket.h>
int main(void) { int p = 0; return rresvport_af(&p, AF_INET); }'
check MKFB_HAVE_INET6_RTH_INIT link '#define _GNU_SOURCE 1
#include <netinet/in.h>
#include <netinet/ip6.h>
int main(void) { char b[64]; return inet6_rth_init(b, 64, 0, 0) == 0; }'
check MKFB_HAVE_RCMD link '#include <netdb.h>
#include <unistd.h>
int main(void) { char *h = "x"; return rcmd(&h, 514, "a", "b", "c", 0); }'
check MKFB_HAVE_GLOB_ALTDIRFUNC compile '#include <glob.h>
int f = GLOB_ALTDIRFUNC;'
check MKFB_HAVE_B64_NTOP link '#include <sys/types.h>
#include <netinet/in.h>
#include <resolv.h>
int main(void) { char b[8]; return b64_ntop((const unsigned char *)"a", 1, b, 8); }'
check MKFB_HAVE_UNDELETE link '#include <unistd.h>
int main(void) { return undelete("/"); }'
check MKFB_HAVE_CFMAKESANE link '#include <termios.h>
int main(void) { struct termios t; cfmakesane(&t); return 0; }'
check MKFB_HAVE_TCSETSID link '#include <termios.h>
int main(void) { return tcsetsid(0, 0); }'
check MKFB_HAVE_PIPE2 link '#include <unistd.h>
int main(void) { int p[2]; return pipe2(p, 0); }'
check MKFB_HAVE_STRVERSCMP link '#define _GNU_SOURCE 1
#include <string.h>
int main(void) { return strverscmp("a", "b"); }'
check MKFB_HAVE_MEMRCHR link '#define _GNU_SOURCE 1
#include <string.h>
int main(void) { return memrchr("a", 0, 1) == 0; }'
check MKFB_HAVE_QSORT_S link '#define __STDC_WANT_LIB_EXT1__ 1
#include <stdlib.h>
static int c(const void *a, const void *b, void *t) { return 0; }
int main(void) { int v[2]; return qsort_s(v, 2, sizeof(int), c, 0); }'
check MKFB_HAVE_RECALLOCARRAY link '#include <stdlib.h>
int main(void) { return recallocarray(0, 0, 1, 1) == 0; }'
check MKFB_HAVE_PTHREAD_CONDATTR_SETCLOCK link '#include <pthread.h>
#include <time.h>
int main(void) { pthread_condattr_t a; pthread_condattr_init(&a);
    return pthread_condattr_setclock(&a, CLOCK_MONOTONIC); }' -lpthread
check MKFB_HAVE_POSIX_FADVISE link '#include <fcntl.h>
int main(void) { return posix_fadvise(0, 0, 0, POSIX_FADV_NORMAL); }'
check MKFB_HAVE_OPENSSL compile '#include <openssl/bn.h>
int x;'
# PAM's headers (OpenPAM on macOS; Fedora's pam-devel).  Without them
# build.sh turns FreeBSD's PAM option off, and the programs that
# call PAM (cron, atrun, lock, su, login, passwd) are not built.
check MKFB_HAVE_PAM compile '#include <security/pam_appl.h>
int x;'
# The host's OpenBSM (macOS): FreeBSD's libbsm (lib/libbsm) does not
# build against its headers, and the programs link the host's.
check MKFB_HAVE_LIBBSM link '#include <bsm/libbsm.h>
int main(void) { return au_open(); }' -lbsm
# The host's libedit, with the parts FreeBSD's sh uses: histedit.h,
# filecomplete.h and fn_complete2() (macOS's libedit and the portable
# libedit have neither).  Without them build.sh builds FreeBSD's
# lib/libedit into the stage.
check MKFB_HAVE_LIBEDIT link '#include <stdio.h>
#include <histedit.h>
#include <filecomplete.h>
int main(void) { return el_init("t", stdin, stdout, stderr) == 0 ||
    fn_complete2 == 0; }' -ledit
# The host's libbz2 (bzlib.h and -lbz2), which grep needs; without it
# build.sh builds FreeBSD's lib/libbz2 into the stage.
check MKFB_HAVE_LIBBZ2 link '#include <stdio.h>
#include <bzlib.h>
int main(void) { return BZ2_bzlibVersion() == NULL; }' -lbz2
# The host's liblzma and libzstd, which gzip and xz need; without them
# build.sh builds FreeBSD's lib/liblzma and lib/libzstd into the stage
# (Fedora without xz-devel; macOS has neither).
check MKFB_HAVE_LIBLZMA link '#include <lzma.h>
int main(void) { return lzma_version_number() == 0; }' -llzma
# FreeBSD's zstd(1) also calls the library's thread pool (POOL_create),
# which Fedora's libzstd exports and Debian's does not; without it the
# build uses FreeBSD's libzstd, as FreeBSD does.
check MKFB_HAVE_LIBZSTD link '#include <stddef.h>
#include <zstd.h>
void *POOL_create(size_t, size_t);
int main(void) { return ZSTD_versionNumber() == 0 || POOL_create(1, 1) == NULL; }' -lzstd
