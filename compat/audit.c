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
 * FreeBSD's audit(2) calls on a system without BSM audit: what
 * FreeBSD's kernel does when it is built without "options AUDIT".
 * Linux, NetBSD and OpenBSD have no BSM audit; macOS has the calls.
 */
#if defined(__linux__) || defined(__NetBSD__) || defined(__OpenBSD__)

#include <errno.h>

#include <bsm/audit.h>

int
getaudit(struct auditinfo *ai)
{

	errno = ENOSYS;
	return (-1);
}

int
getaudit_addr(struct auditinfo_addr *aia, int len)
{

	errno = ENOSYS;
	return (-1);
}

int
getauid(au_id_t *auid)
{

	errno = ENOSYS;
	return (-1);
}

int
setaudit(const struct auditinfo *ai)
{

	errno = ENOSYS;
	return (-1);
}

int
setaudit_addr(const struct auditinfo_addr *aia, int len)
{

	errno = ENOSYS;
	return (-1);
}

int
setauid(const au_id_t *auid)
{

	errno = ENOSYS;
	return (-1);
}

int
audit(const void *record, int len)
{

	errno = ENOSYS;
	return (-1);
}

int
auditon(int cmd, void *data, int len)
{

	errno = ENOSYS;
	return (-1);
}

#endif /* __linux__ || __NetBSD__ || __OpenBSD__ */
