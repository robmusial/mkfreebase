/*-
 * Copyright (c) 2026 Rob Musial
 * Author: Rob Musial <rob@musials.net>
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 *    list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * mkfreebase: functions of FreeBSD's <stdlib.h> that the host's may
 * lack, and FreeBSD's qsort(3).
 */
#include_next <stdlib.h>

#ifndef _MKFB_STDLIB_H_
#define	_MKFB_STDLIB_H_

#include <sys/types.h>
#include <mkfb_config.h>

/* rpmatch(3): libegacy has FreeBSD's; musl does not declare one. */
#ifndef MKFB_HAVE_RPMATCH
__BEGIN_DECLS
int	rpmatch(const char *);
__END_DECLS
#endif

#ifndef MKFB_HAVE_GETBSIZE
char	*getbsize(int *, long *);
#endif
#ifndef MKFB_HAVE_DEVNAME
char	*devname(dev_t, mode_t);
char	*devname_r(dev_t, mode_t, char *, int);
#endif
#ifndef MKFB_HAVE_QSORT_S
/* errno_t and rsize_t, written as the types they are. */
int	qsort_s(void *, size_t, size_t,
	    int (*)(const void *, const void *, void *), void *);
#endif
#ifndef MKFB_HAVE_RECALLOCARRAY
void	*recallocarray(void *, size_t, size_t, size_t);
#endif
#ifndef MKFB_HAVE_FDEVNAME_R
char	*fdevname(int);
char	*fdevname_r(int, char *, int);
#endif


/*
 * FreeBSD's qsort(3) on every host (compat/qsort.c).  qsort is not
 * stable: elements that compare equal come out in an order that
 * depends on the algorithm, and programs print that order (rcorder(8)
 * among them).  C only: C++ code names it std::qsort.
 */
#ifndef __cplusplus
void	mkfb_qsort(void *, size_t, size_t,
	    int (*)(const void *, const void *));
#undef	qsort
#define	qsort	mkfb_qsort
#endif

#endif /* !_MKFB_STDLIB_H_ */
