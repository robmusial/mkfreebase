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
check MKFB_HAVE___ISTHREADED link 'extern int __isthreaded;
int main(void) { return __isthreaded; }'
check MKFB_HAVE_DLFUNC link '#include <dlfcn.h>
int main(void) { return dlfunc(0, "x") != 0; }'
