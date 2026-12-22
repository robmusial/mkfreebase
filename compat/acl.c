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
 * FreeBSD's acl(3) functions that the host lacks (see
 * compat/include/common/sys/mkfb_acl.h and compat/include/darwin/sys/acl.h).
 */
#include <sys/types.h>

#include <errno.h>
#include <stdlib.h>

#include <sys/acl.h>

int
acl_is_trivial_np(const acl_t acl, int *trivial)
{
	(void)acl;
	*trivial = 1;
	return (0);
}

#if defined(__linux__) || defined(__OpenBSD__)
static void *
notsup(void)
{
	errno = EOPNOTSUPP;
	return (NULL);
}

int
acl_free(void *obj)
{
	free(obj);
	return (0);
}

acl_t
acl_get_fd_np(int fd, acl_type_t type)
{
	(void)fd;
	(void)type;
	return (notsup());
}

acl_t
acl_get_file(const char *path, acl_type_t type)
{
	(void)path;
	(void)type;
	return (notsup());
}

acl_t
acl_get_link_np(const char *path, acl_type_t type)
{
	(void)path;
	(void)type;
	return (notsup());
}

int
acl_set_fd(int fd, acl_t acl)
{
	(void)fd;
	(void)acl;
	errno = EOPNOTSUPP;
	return (-1);
}

int
acl_set_fd_np(int fd, acl_t acl, acl_type_t type)
{
	(void)fd;
	(void)acl;
	(void)type;
	errno = EOPNOTSUPP;
	return (-1);
}

int
acl_set_file(const char *path, acl_type_t type, acl_t acl)
{
	(void)path;
	(void)acl;
	(void)type;
	errno = EOPNOTSUPP;
	return (-1);
}

int
acl_set_link_np(const char *path, acl_type_t type, acl_t acl)
{
	(void)path;
	(void)acl;
	(void)type;
	errno = EOPNOTSUPP;
	return (-1);
}

char *
acl_to_text(acl_t acl, ssize_t *len)
{
	(void)acl;
	(void)len;
	return (notsup());
}

char *
acl_to_text_np(acl_t acl, ssize_t *len, int flags)
{
	(void)acl;
	(void)len;
	(void)flags;
	return (notsup());
}
#endif /* __linux__ || __OpenBSD__ */
