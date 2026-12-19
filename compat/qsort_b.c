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
 * qsort_b(3), FreeBSD's qsort(3) with a block for the comparison, for
 * FreeBSD's fts.c, which libmkfb builds without the blocks extension.
 * No program in FreeBSD's base system calls fts_open_b(3), the only
 * caller; this keeps fts.c's reference resolved.
 */
#include <stddef.h>
#include <stdlib.h>

#include "../upstream/freebsd/lib/libc/include/block_abi.h"

typedef DECLARE_BLOCK(int, cmp_block, const void *, const void *);

void	qsort_b(void *, size_t, size_t, cmp_block);

static __thread cmp_block current;

static int
call(const void *a, const void *b)
{
	return (CALL_BLOCK(current, a, b));
}

void
qsort_b(void *base, size_t nel, size_t width, cmp_block compar)
{
	cmp_block saved = current;

	current = compar;
	qsort(base, nel, width, call);
	current = saved;
}
