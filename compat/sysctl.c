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
 * FreeBSD's sysctl(3) on Linux, NetBSD and OpenBSD (see
 * compat/include/common/sys/mkfb_sysctl.h).
 */
#if defined(__linux__) || defined(__NetBSD__) || defined(__OpenBSD__)

#include <sys/types.h>
#include <sys/utsname.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <sys/mount.h>
#include <sys/sysctl.h>

#if defined(__NetBSD__) || defined(__OpenBSD__)
#include "bsd_native.h"
#endif

#undef sysctl
#undef sysctlbyname
#undef sysctlnametomib

/* compat/kinfo_proc.c */
int	mkfb_sysctl_kern_proc(const int *, u_int, void *, size_t *);
int	mkfb_sysctl_procname(const char *, void *, size_t *, int *);
int	mkfb_sysctl_vmname(const char *, void *, size_t *, int *);

enum kind { STR, INT, LONG };

static const struct name {
	const char	*name;
	int		 mib[2];
} names[] = {
	{ "kern.ostype",	{ CTL_KERN, KERN_OSTYPE } },
	{ "kern.osrelease",	{ CTL_KERN, KERN_OSRELEASE } },
	{ "kern.version",	{ CTL_KERN, KERN_VERSION } },
	{ "kern.hostname",	{ CTL_KERN, KERN_HOSTNAME } },
	{ "kern.argmax",	{ CTL_KERN, KERN_ARGMAX } },
	{ "kern.osreldate",	{ CTL_KERN, KERN_OSRELDATE } },
	{ "kern.clockrate",	{ CTL_KERN, KERN_CLOCKRATE } },
	{ "kern.boottime",	{ CTL_KERN, KERN_BOOTTIME } },
	{ "user.cs_path",	{ CTL_USER, USER_CS_PATH } },
	{ "hw.machine",		{ CTL_HW, HW_MACHINE } },
	{ "hw.machine_arch",	{ CTL_HW, HW_MACHINE_ARCH } },
	{ "hw.ncpu",		{ CTL_HW, HW_NCPU } },
	{ "hw.pagesize",	{ CTL_HW, HW_PAGESIZE } },
	{ "hw.physmem",		{ CTL_HW, HW_PHYSMEM } },
	{ "hw.realmem",		{ CTL_HW, HW_REALMEM } },
	{ NULL,			{ 0, 0 } }
};

static int
answer(void *oldp, size_t *oldlenp, const void *val, size_t len)
{
	if (oldp == NULL) {
		*oldlenp = len;
		return (0);
	}
	if (*oldlenp < len) {
		memcpy(oldp, val, *oldlenp);
		errno = ENOMEM;
		return (-1);
	}
	memcpy(oldp, val, len);
	*oldlenp = len;
	return (0);
}

int
mkfb_sysctl(const int *name, u_int namelen, void *oldp, size_t *oldlenp,
    const void *newp, size_t newlen)
{
	struct utsname u;
	const char *s = NULL;
	int ival;
	long lval;
	int64_t qval;

	if (newp != NULL || newlen != 0) {
		errno = EPERM;
		return (-1);
	}
	/* kern.proc: the processes (compat/kinfo_proc.c). */
	if (namelen >= 3 && name[0] == CTL_KERN && name[1] == KERN_PROC)
		return (mkfb_sysctl_kern_proc(name, namelen, oldp, oldlenp));
	if (namelen != 2 || uname(&u) == -1) {
		errno = ENOENT;
		return (-1);
	}
	switch (name[0] << 8 | name[1]) {
	case CTL_KERN << 8 | KERN_OSTYPE:
		s = u.sysname;
		break;
	case CTL_KERN << 8 | KERN_OSRELEASE:
		s = u.release;
		break;
	case CTL_KERN << 8 | KERN_VERSION:
		s = u.version;
		break;
	case CTL_KERN << 8 | KERN_HOSTNAME:
		s = u.nodename;
		break;
	case CTL_HW << 8 | HW_MACHINE:
		s = u.machine;
		break;
	case CTL_HW << 8 | HW_MACHINE_ARCH:
#if defined(__NetBSD__) || defined(__OpenBSD__)
		/* Not always the machine: NetBSD's evbarm is aarch64. */
		s = mkfb_bsd_machine_arch();
#else
		s = u.machine;
#endif
		break;
	case CTL_KERN << 8 | KERN_ARGMAX:
		ival = (int)sysconf(_SC_ARG_MAX);
		return (answer(oldp, oldlenp, &ival, sizeof(ival)));
	case CTL_KERN << 8 | KERN_OSRELDATE:
		ival = 0;
		return (answer(oldp, oldlenp, &ival, sizeof(ival)));
	case CTL_KERN << 8 | KERN_CLOCKRATE: {
		/* FreeBSD's on amd64: hz 1000, stathz 127, profhz 8128. */
		struct clockinfo ci = { 1000, 1000, 0, 127, 8128 };

#if defined(__NetBSD__) || defined(__OpenBSD__)
		(void)mkfb_bsd_clockrate(&ci.hz, &ci.tick, &ci.stathz,
		    &ci.profhz);
#endif
		return (answer(oldp, oldlenp, &ci, sizeof(ci)));
	}
	case CTL_KERN << 8 | KERN_BOOTTIME: {
		struct timespec rt, up;
		struct timeval tv;

#if defined(__NetBSD__) || defined(__OpenBSD__)
		int64_t sec;
		int32_t usec;

		if (mkfb_bsd_boottime(&sec, &usec) == -1)
			return (-1);
		tv.tv_sec = (time_t)sec;
		tv.tv_usec = (suseconds_t)usec;
		(void)rt;
		(void)up;
#else
		/* The real time less the time since boot. */
		if (clock_gettime(CLOCK_REALTIME, &rt) == -1 ||
		    clock_gettime(CLOCK_BOOTTIME, &up) == -1)
			return (-1);
		rt.tv_sec -= up.tv_sec;
		rt.tv_nsec -= up.tv_nsec;
		if (rt.tv_nsec < 0) {
			rt.tv_sec--;
			rt.tv_nsec += 1000000000;
		}
		tv.tv_sec = rt.tv_sec;
		tv.tv_usec = rt.tv_nsec / 1000;
#endif
		return (answer(oldp, oldlenp, &tv, sizeof(tv)));
	}
	case CTL_USER << 8 | USER_CS_PATH: {
		char path[1024];
		size_t n;

		if ((n = confstr(_CS_PATH, path, sizeof(path))) == 0 ||
		    n > sizeof(path)) {
			errno = ENOENT;
			return (-1);
		}
		return (answer(oldp, oldlenp, path, n));
	}
	case CTL_HW << 8 | HW_NCPU:
		ival = (int)sysconf(_SC_NPROCESSORS_ONLN);
		return (answer(oldp, oldlenp, &ival, sizeof(ival)));
	case CTL_HW << 8 | HW_PAGESIZE:
		ival = (int)sysconf(_SC_PAGESIZE);
		return (answer(oldp, oldlenp, &ival, sizeof(ival)));
	case CTL_HW << 8 | HW_PHYSMEM:
	case CTL_HW << 8 | HW_REALMEM:
		lval = sysconf(_SC_PHYS_PAGES);
		qval = (int64_t)lval * sysconf(_SC_PAGESIZE);
		lval = (long)qval;
		return (answer(oldp, oldlenp, &lval, sizeof(lval)));
	default:
		errno = ENOENT;
		return (-1);
	}
	return (answer(oldp, oldlenp, s, strlen(s) + 1));
}

int
mkfb_sysctlnametomib(const char *sname, int *mibp, size_t *sizep)
{
	int i;

	for (i = 0; names[i].name != NULL; i++)
		if (strcmp(names[i].name, sname) == 0) {
			if (*sizep < 2) {
				errno = ENOMEM;
				return (-1);
			}
			mibp[0] = names[i].mib[0];
			mibp[1] = names[i].mib[1];
			*sizep = 2;
			return (0);
		}
	errno = ENOENT;
	return (-1);
}

int
mkfb_sysctlbyname(const char *sname, void *oldp, size_t *oldlenp,
    const void *newp, size_t newlen)
{
	int mib[CTL_MAXNAME];
	size_t len = CTL_MAXNAME;
	int rv;

	if (mkfb_sysctl_procname(sname, oldp, oldlenp, &rv) ||
	    mkfb_sysctl_vmname(sname, oldp, oldlenp, &rv))
		return (newp != NULL || newlen != 0 ? (errno = EPERM, -1) : rv);
	if (strcmp(sname, "vfs.conflist") == 0) {
		if (newp != NULL || newlen != 0) {
			errno = EPERM;
			return (-1);
		}
		return (mkfb_vfsconflist(oldp, oldlenp));
	}

	if (mkfb_sysctlnametomib(sname, mib, &len) == -1)
		return (-1);
	return (mkfb_sysctl(mib, (u_int)len, oldp, oldlenp, newp, newlen));
}

#endif /* __linux__ || __NetBSD__ || __OpenBSD__ */
