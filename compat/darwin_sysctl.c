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
 * sysctlbyname(3) on macOS with FreeBSD's vfs.conflist (see
 * compat/include/darwin/sys/sysctl.h): the file system types of the
 * mounted file systems, those not stored locally flagged
 * VFCF_NETWORK.  Every other name goes to macOS.
 */
#ifdef __APPLE__

#include <sys/param.h>
#include <sys/mount.h>
#include <sys/sysctl.h>

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#undef sysctl
#undef sysctlbyname

/* compat/kinfo_proc.c */
int	mkfb_sysctl_kern_proc(const int *, u_int, void *, size_t *);
int	mkfb_sysctl_procname(const char *, void *, size_t *, int *);
int	mkfb_sysctl_vmname(const char *, void *, size_t *, int *);

static int
conflist(void *oldp, size_t *oldlenp)
{
	struct statfs *mnt;
	struct xvfsconf *vfc = oldp;
	size_t n = 0, max, i;
	int count, j, seen;

	if ((count = getmntinfo(&mnt, MNT_NOWAIT)) <= 0)
		return (-1);
	max = oldp == NULL ? (size_t)count : *oldlenp / sizeof(*vfc);
	for (j = 0; j < count; j++) {
		seen = 0;
		for (i = 0; oldp != NULL && i < n; i++)
			if (strcmp(vfc[i].vfc_name, mnt[j].f_fstypename) == 0) {
				/* The reference count: mounts of the type. */
				vfc[i].vfc_refcount++;
				seen = 1;
			}
		if (seen)
			continue;
		if (n == max)
			break;
		if (oldp != NULL) {
			memset(&vfc[n], 0, sizeof(vfc[n]));
			(void)strlcpy(vfc[n].vfc_name, mnt[j].f_fstypename,
			    sizeof(vfc[n].vfc_name));
			vfc[n].vfc_typenum = (int)mnt[j].f_type;
			vfc[n].vfc_refcount = 1;
			if ((mnt[j].f_flags & MNT_LOCAL) == 0)
				vfc[n].vfc_flags |= VFCF_NETWORK;
			/* As FreeBSD's devfs. */
			if (strcmp(mnt[j].f_fstypename, "devfs") == 0)
				vfc[n].vfc_flags |= VFCF_SYNTHETIC;
		}
		n++;
	}
	*oldlenp = n * sizeof(*vfc);
	return (0);
}

/*
 * hw.machine_arch by number, which uname -p asks for: macOS's header
 * has HW_MACHINE_ARCH and its kernel answers ENOENT.  The answer is
 * hw.machine's, as on Linux (compat/sysctl.c).
 */
int
mkfb_sysctl(int *name, u_int namelen, void *oldp, size_t *oldlenp,
    void *newp, size_t newlen)
{
	int mib[2] = { CTL_HW, HW_MACHINE };

	/* kern.proc with FreeBSD's struct kinfo_proc (compat/kinfo_proc.c). */
	if (namelen >= 3 && name[0] == CTL_KERN && name[1] == KERN_PROC &&
	    newp == NULL)
		return (mkfb_sysctl_kern_proc(name, namelen, oldp, oldlenp));
	if (namelen == 2 && name[0] == CTL_HW && name[1] == HW_MACHINE_ARCH &&
	    newp == NULL)
		return (sysctl(mib, 2, oldp, oldlenp, NULL, 0));
	return (sysctl(name, namelen, oldp, oldlenp, newp, newlen));
}

int
mkfb_sysctlbyname(const char *name, void *oldp, size_t *oldlenp,
    void *newp, size_t newlen)
{
	int rv;

	if (strcmp(name, "vfs.conflist") == 0) {
		if (newp != NULL || newlen != 0) {
			errno = EPERM;
			return (-1);
		}
		return (conflist(oldp, oldlenp));
	}
	if (newp == NULL && (mkfb_sysctl_procname(name, oldp, oldlenp, &rv) ||
	    mkfb_sysctl_vmname(name, oldp, oldlenp, &rv)))
		return (rv);
	return (sysctlbyname(name, oldp, oldlenp, newp, newlen));
}

int
fhstat(const fhandle_t *fhp, struct stat *sb)
{
	(void)fhp;
	(void)sb;
	errno = EOPNOTSUPP;
	return (-1);
}

#endif /* __APPLE__ */
