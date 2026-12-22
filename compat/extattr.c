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
 * FreeBSD's extattr(2) calls on the host's extended attributes.
 *
 * On Linux, FreeBSD's user namespace is the "user." namespace and its
 * system namespace, which only a privileged process may use, the
 * "trusted." namespace.  On macOS, which has no namespaces, the user
 * namespace holds all attributes and the system namespace is empty.
 * OpenBSD has no extended attributes: every call fails with
 * EOPNOTSUPP, as on a FreeBSD file system without them.
 *
 * extattr_list_*() returns FreeBSD's format: each name preceded by
 * its length in one byte, without the namespace prefix and without
 * a terminating NUL.
 */
#include <sys/types.h>
#ifndef __OpenBSD__
#include <sys/xattr.h>
#endif
#include <sys/extattr.h>

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef ENOATTR
#define	ENOATTR	ENODATA
#endif
/* OpenBSD has ENOATTR and no ENODATA; no call there reports either. */
#ifndef ENODATA
#define	ENODATA	ENOATTR
#endif

#ifdef __OpenBSD__
#define	NOXATTR() do {						\
	(void)how; (void)path; (void)fd;				\
	errno = EOPNOTSUPP;						\
	return (-1);							\
} while (0)
#endif

enum how { BYPATH, BYLINK, BYFD };

#ifdef __APPLE__
#define	PREFIX_USER	""
#define	PREFIX_SYSTEM	NULL
#else
#define	PREFIX_USER	"user."
#define	PREFIX_SYSTEM	"trusted."
#endif

static const char *
prefix(int ns)
{
	const char *p;

	switch (ns) {
	case EXTATTR_NAMESPACE_USER:
		p = PREFIX_USER;
		break;
	case EXTATTR_NAMESPACE_SYSTEM:
		p = PREFIX_SYSTEM;
		break;
	default:
		p = NULL;
		break;
	}
	if (p == NULL)
		errno = EINVAL;
	return (p);
}

static int
fullname(char *buf, size_t len, int ns, const char *name)
{
	const char *p;

	if ((p = prefix(ns)) == NULL)
		return (-1);
	if ((size_t)snprintf(buf, len, "%s%s", p, name) >= len) {
		errno = ENAMETOOLONG;
		return (-1);
	}
	return (0);
}

static ssize_t
xget(enum how how, const char *path, int fd, const char *name, void *data,
    size_t n)
{
#ifdef __OpenBSD__
	(void)name; (void)data; (void)n;
	NOXATTR();
#elif defined(__APPLE__)
	switch (how) {
	case BYPATH:
		return (getxattr(path, name, data, n, 0, 0));
	case BYLINK:
		return (getxattr(path, name, data, n, 0, XATTR_NOFOLLOW));
	default:
		return (fgetxattr(fd, name, data, n, 0, 0));
	}
#else
	switch (how) {
	case BYPATH:
		return (getxattr(path, name, data, n));
	case BYLINK:
		return (lgetxattr(path, name, data, n));
	default:
		return (fgetxattr(fd, name, data, n));
	}
#endif
}

static ssize_t
xset(enum how how, const char *path, int fd, const char *name,
    const void *data, size_t n)
{
	int rv;

#ifdef __OpenBSD__
	(void)name; (void)data; (void)n;
	rv = -1;
	NOXATTR();
#elif defined(__APPLE__)
	switch (how) {
	case BYPATH:
		rv = setxattr(path, name, data, n, 0, 0);
		break;
	case BYLINK:
		rv = setxattr(path, name, data, n, 0, XATTR_NOFOLLOW);
		break;
	default:
		rv = fsetxattr(fd, name, data, n, 0, 0);
		break;
	}
#else
	switch (how) {
	case BYPATH:
		rv = setxattr(path, name, data, n, 0);
		break;
	case BYLINK:
		rv = lsetxattr(path, name, data, n, 0);
		break;
	default:
		rv = fsetxattr(fd, name, data, n, 0);
		break;
	}
#endif
	return (rv == 0 ? (ssize_t)n : -1);
}

static int
xdel(enum how how, const char *path, int fd, const char *name)
{
#ifdef __OpenBSD__
	(void)name;
	NOXATTR();
#elif defined(__APPLE__)
	switch (how) {
	case BYPATH:
		return (removexattr(path, name, 0));
	case BYLINK:
		return (removexattr(path, name, XATTR_NOFOLLOW));
	default:
		return (fremovexattr(fd, name, 0));
	}
#else
	switch (how) {
	case BYPATH:
		return (removexattr(path, name));
	case BYLINK:
		return (lremovexattr(path, name));
	default:
		return (fremovexattr(fd, name));
	}
#endif
}

static ssize_t
xlist(enum how how, const char *path, int fd, char *buf, size_t n)
{
#ifdef __OpenBSD__
	(void)buf; (void)n;
	NOXATTR();
#elif defined(__APPLE__)
	switch (how) {
	case BYPATH:
		return (listxattr(path, buf, n, 0));
	case BYLINK:
		return (listxattr(path, buf, n, XATTR_NOFOLLOW));
	default:
		return (flistxattr(fd, buf, n, 0));
	}
#else
	switch (how) {
	case BYPATH:
		return (listxattr(path, buf, n));
	case BYLINK:
		return (llistxattr(path, buf, n));
	default:
		return (flistxattr(fd, buf, n));
	}
#endif
}

static ssize_t
get(enum how how, const char *path, int fd, int ns, const char *name,
    void *data, size_t n)
{
	char full[512];
	ssize_t rv;

	if (fullname(full, sizeof(full), ns, name) == -1)
		return (-1);
	rv = xget(how, path, fd, full, data, data == NULL ? 0 : n);
	if (rv == -1 && errno == ENODATA)
		errno = ENOATTR;
	return (rv);
}

static ssize_t
set(enum how how, const char *path, int fd, int ns, const char *name,
    const void *data, size_t n)
{
	char full[512];

	if (fullname(full, sizeof(full), ns, name) == -1)
		return (-1);
	return (xset(how, path, fd, full, data, n));
}

static int
del(enum how how, const char *path, int fd, int ns, const char *name)
{
	char full[512];
	int rv;

	if (fullname(full, sizeof(full), ns, name) == -1)
		return (-1);
	rv = xdel(how, path, fd, full);
	if (rv == -1 && errno == ENODATA)
		errno = ENOATTR;
	return (rv);
}

static ssize_t
list(enum how how, const char *path, int fd, int ns, void *data, size_t n)
{
	const char *p, *pre;
	char *names, *q;
	ssize_t len, out;
	size_t plen, nlen;

	if (ns == EXTATTR_NAMESPACE_SYSTEM && PREFIX_SYSTEM == NULL)
		return (0);
	if ((pre = prefix(ns)) == NULL)
		return (-1);
	plen = strlen(pre);
	if ((len = xlist(how, path, fd, NULL, 0)) <= 0)
		return (len);
	if ((names = malloc((size_t)len)) == NULL)
		return (-1);
	if ((len = xlist(how, path, fd, names, (size_t)len)) == -1) {
		free(names);
		return (-1);
	}
	out = 0;
	for (p = names; p < names + len; p += strlen(p) + 1) {
		if (strncmp(p, pre, plen) != 0)
			continue;
		nlen = strlen(p + plen);
		if (nlen > 255)
			continue;
		if (data != NULL) {
			if ((size_t)out + 1 + nlen > n)
				break;
			q = (char *)data + out;
			*q = (char)nlen;
			memcpy(q + 1, p + plen, nlen);
		}
		out += (ssize_t)(1 + nlen);
	}
	free(names);
	return (out);
}

ssize_t
extattr_get_file(const char *path, int ns, const char *name, void *data,
    size_t n)
{
	return (get(BYPATH, path, -1, ns, name, data, n));
}

ssize_t
extattr_get_link(const char *path, int ns, const char *name, void *data,
    size_t n)
{
	return (get(BYLINK, path, -1, ns, name, data, n));
}

ssize_t
extattr_get_fd(int fd, int ns, const char *name, void *data, size_t n)
{
	return (get(BYFD, NULL, fd, ns, name, data, n));
}

ssize_t
extattr_set_file(const char *path, int ns, const char *name,
    const void *data, size_t n)
{
	return (set(BYPATH, path, -1, ns, name, data, n));
}

ssize_t
extattr_set_link(const char *path, int ns, const char *name,
    const void *data, size_t n)
{
	return (set(BYLINK, path, -1, ns, name, data, n));
}

ssize_t
extattr_set_fd(int fd, int ns, const char *name, const void *data,
    size_t n)
{
	return (set(BYFD, NULL, fd, ns, name, data, n));
}

int
extattr_delete_file(const char *path, int ns, const char *name)
{
	return (del(BYPATH, path, -1, ns, name));
}

int
extattr_delete_link(const char *path, int ns, const char *name)
{
	return (del(BYLINK, path, -1, ns, name));
}

int
extattr_delete_fd(int fd, int ns, const char *name)
{
	return (del(BYFD, NULL, fd, ns, name));
}

ssize_t
extattr_list_file(const char *path, int ns, void *data, size_t n)
{
	return (list(BYPATH, path, -1, ns, data, n));
}

ssize_t
extattr_list_link(const char *path, int ns, void *data, size_t n)
{
	return (list(BYLINK, path, -1, ns, data, n));
}

ssize_t
extattr_list_fd(int fd, int ns, void *data, size_t n)
{
	return (list(BYFD, NULL, fd, ns, data, n));
}
