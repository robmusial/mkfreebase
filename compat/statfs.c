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
 * FreeBSD's statfs(2), fstatfs(2), getfsstat(2) and getmntinfo(3) on
 * Linux (see compat/include/linux/sys/statfs.h).  The mounted file
 * systems come from /proc/self/mountinfo, the numbers from statvfs(3).
 */
#ifdef __linux__

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/sysmacros.h>

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <sys/mount.h>

#undef statfs
#undef fstatfs
#undef getfsstat
#undef getmntinfo
#undef fhstat
#undef getfh

struct mnt {
	dev_t	dev;
	char	type[MFSNAMELEN];
	char	from[MNAMELEN];
	char	on[MNAMELEN];
	uint64_t flags;
};

/* File systems whose data is not on this machine. */
static const char *const remote[] = {
	"9p", "afs", "ceph", "cifs", "coda", "fuse.sshfs", "gfs2",
	"glusterfs", "lustre", "ncpfs", "nfs", "nfs4", "ocfs2", "smb3",
	"smbfs", "virtiofs", NULL
};

/* Undo the octal escapes of /proc/self/mountinfo (\040 and others). */
static void
unescape(char *s)
{
	char *d = s;

	while (*s != '\0') {
		if (s[0] == '\\' && s[1] >= '0' && s[1] <= '3' &&
		    s[2] >= '0' && s[2] <= '7' && s[3] >= '0' && s[3] <= '7') {
			*d++ = (char)((s[1] - '0') << 6 | (s[2] - '0') << 3 |
			    (s[3] - '0'));
			s += 4;
		} else
			*d++ = *s++;
	}
	*d = '\0';
}

static uint64_t
mount_flags(const char *opts, const char *type, const char *on)
{
	char buf[1024], *o, *p;
	uint64_t flags = MNT_LOCAL;
	int i;

	(void)strlcpy(buf, opts, sizeof(buf));
	for (p = buf; (o = strsep(&p, ",")) != NULL;) {
		if (strcmp(o, "ro") == 0)
			flags |= MNT_RDONLY;
		else if (strcmp(o, "nosuid") == 0)
			flags |= MNT_NOSUID;
		else if (strcmp(o, "noexec") == 0)
			flags |= MNT_NOEXEC;
		else if (strcmp(o, "noatime") == 0)
			flags |= MNT_NOATIME;
		else if (strcmp(o, "sync") == 0)
			flags |= MNT_SYNCHRONOUS;
		else if (strcmp(o, "nosymfollow") == 0)
			flags |= MNT_NOSYMFOLLOW;
	}
	for (i = 0; remote[i] != NULL; i++)
		if (strcmp(type, remote[i]) == 0)
			flags &= ~MNT_LOCAL;
	if (strcmp(on, "/") == 0)
		flags |= MNT_ROOTFS;
	return (flags);
}

/*
 * Read the mount table.  Returns the number of entries, or -1; *mp is
 * allocated and must be freed.
 */
static int
read_mounts(struct mnt **mp)
{
	char *line = NULL, *f[32], *p, opts[1024];
	size_t cap = 0;
	struct mnt *m = NULL, *n;
	int count = 0, size = 0, nf, sep;
	unsigned int maj, min;
	FILE *fp;

	if ((fp = fopen("/proc/self/mountinfo", "re")) == NULL)
		return (-1);
	while (getline(&line, &cap, fp) > 0) {
		line[strcspn(line, "\n")] = '\0';
		for (nf = 0, p = line; nf < 32 && (f[nf] = strsep(&p, " ")) !=
		    NULL; nf++)
			;
		for (sep = 6; sep < nf && strcmp(f[sep], "-") != 0; sep++)
			;
		if (nf < 10 || sep + 2 >= nf ||
		    sscanf(f[2], "%u:%u", &maj, &min) != 2)
			continue;
		if (count == size) {
			size = size ? size * 2 : 64;
			if ((n = realloc(m, size * sizeof(*m))) == NULL) {
				free(m);
				free(line);
				(void)fclose(fp);
				return (-1);
			}
			m = n;
		}
		unescape(f[4]);
		unescape(f[sep + 2]);
		n = &m[count++];
		memset(n, 0, sizeof(*n));
		n->dev = makedev(maj, min);
		(void)strlcpy(n->type, f[sep + 1], sizeof(n->type));
		(void)strlcpy(n->from, f[sep + 2], sizeof(n->from));
		(void)strlcpy(n->on, f[4], sizeof(n->on));
		/* Per-mount options, then the super block's. */
		(void)snprintf(opts, sizeof(opts), "%s,%s", f[5],
		    sep + 3 < nf ? f[sep + 3] : "");
		n->flags = mount_flags(opts, n->type, n->on);
	}
	free(line);
	(void)fclose(fp);
	*mp = m;
	return (count);
}

static void
fill(struct statfs *sf, const struct mnt *m, const struct statvfs *sv)
{
	memset(sf, 0, sizeof(*sf));
	sf->f_version = STATFS_VERSION;
	if (m != NULL) {
		sf->f_flags = m->flags;
		(void)strlcpy(sf->f_fstypename, m->type,
		    sizeof(sf->f_fstypename));
		(void)strlcpy(sf->f_mntfromname, m->from,
		    sizeof(sf->f_mntfromname));
		(void)strlcpy(sf->f_mntonname, m->on, sizeof(sf->f_mntonname));
		memcpy(&sf->f_fsid, &m->dev, sizeof(m->dev) <
		    sizeof(sf->f_fsid) ? sizeof(m->dev) : sizeof(sf->f_fsid));
	}
	if (sv != NULL) {
		sf->f_bsize = sv->f_frsize ? sv->f_frsize : sv->f_bsize;
		sf->f_iosize = sv->f_bsize;
		sf->f_blocks = sv->f_blocks;
		sf->f_bfree = sv->f_bfree;
		sf->f_bavail = (int64_t)sv->f_bavail;
		sf->f_files = sv->f_files;
		sf->f_ffree = (int64_t)sv->f_ffree;
		sf->f_namemax = (uint32_t)sv->f_namemax;
		if (sv->f_flag & ST_RDONLY)
			sf->f_flags |= MNT_RDONLY;
		if (sv->f_flag & ST_NOSUID)
			sf->f_flags |= MNT_NOSUID;
	}
}

/*
 * The mount that holds a file: the one whose mount point is the longest
 * prefix of the file's path, the last of those in the table if several
 * (a later mount hides an earlier one on the same point).  The device
 * numbers cannot decide it: on btrfs, st_dev names the subvolume, not
 * the device in the mount table.  Without a path, the last mount of
 * the file's device.
 */
static const struct mnt *
find_mount(const struct mnt *m, int n, dev_t dev, const char *path)
{
	const struct mnt *best = NULL;
	size_t len, bestlen = 0;
	int i;

	for (i = 0; i < n; i++) {
		if (path == NULL) {
			if (m[i].dev == dev)
				best = &m[i];
			continue;
		}
		len = strlen(m[i].on);
		if (strncmp(path, m[i].on, len) != 0 ||
		    (path[len] != '/' && path[len] != '\0' && len != 1))
			continue;
		if (best == NULL || len >= bestlen) {
			best = &m[i];
			bestlen = len;
		}
	}
	return (best);
}

static int
statfs_common(const struct stat *sb, const char *path,
    const struct statvfs *sv, struct statfs *buf)
{
	struct mnt *m;
	int n;

	n = read_mounts(&m);
	fill(buf, n > 0 ? find_mount(m, n, sb->st_dev, path) : NULL, sv);
	if (n > 0)
		free(m);
	return (0);
}

int
mkfb_statfs(const char *path, struct statfs *buf)
{
	char real[PATH_MAX];
	struct statvfs sv;
	struct stat sb;

	if (stat(path, &sb) == -1 || statvfs(path, &sv) == -1)
		return (-1);
	return (statfs_common(&sb, realpath(path, real), &sv, buf));
}

int
mkfb_fstatfs(int fd, struct statfs *buf)
{
	char link[64], real[PATH_MAX];
	struct statvfs sv;
	struct stat sb;
	ssize_t len;

	if (fstat(fd, &sb) == -1 || fstatvfs(fd, &sv) == -1)
		return (-1);
	(void)snprintf(link, sizeof(link), "/proc/self/fd/%d", fd);
	len = readlink(link, real, sizeof(real) - 1);
	if (len >= 0)
		real[len] = '\0';
	return (statfs_common(&sb, len >= 0 ? real : NULL, &sv, buf));
}

int
mkfb_getfsstat(struct statfs *buf, long bufsize, int mode)
{
	struct statvfs sv;
	struct mnt *m;
	long max;
	int i, n, serrno;

	(void)mode;
	/*
	 * A mount that this user may not read (EACCES) is listed without
	 * its numbers; the call succeeds and leaves errno alone, as
	 * FreeBSD's does: df(1) reports stat(2)'s error after it.
	 */
	serrno = errno;
	if ((n = read_mounts(&m)) == -1)
		return (-1);
	if (buf == NULL) {
		free(m);
		errno = serrno;
		return (n);
	}
	max = bufsize / (long)sizeof(*buf);
	for (i = 0; i < n && i < max; i++)
		fill(&buf[i], &m[i], statvfs(m[i].on, &sv) == 0 ? &sv : NULL);
	free(m);
	errno = serrno;
	return (i);
}

int
mkfb_getmntinfo(struct statfs **mntbufp, int mode)
{
	static struct statfs *mntbuf;
	static long bufsize;
	int n;

	for (;;) {
		if ((n = mkfb_getfsstat(NULL, 0, mode)) == -1)
			return (0);
		if (bufsize < (long)((n + 1) * sizeof(*mntbuf))) {
			free(mntbuf);
			bufsize = (n + 1) * sizeof(*mntbuf);
			if ((mntbuf = malloc(bufsize)) == NULL) {
				bufsize = 0;
				return (0);
			}
		}
		if ((n = mkfb_getfsstat(mntbuf, bufsize, mode)) == -1)
			return (0);
		if (n * (long)sizeof(*mntbuf) < bufsize)
			break;
	}
	*mntbufp = mntbuf;
	return (n);
}

/*
 * The file system types the kernel knows (/proc/filesystems), as
 * FreeBSD's sysctl vfs.conflist lists them, with the number of mounts
 * of each type as its reference count (updatedb(8) indexes only the
 * types that have mounts).  With vfc == NULL, the size needed.
 */
int
mkfb_vfsconflist(struct xvfsconf *vfc, size_t *lenp)
{
	char line[256], *name, *p;
	struct statfs *mnt;
	size_t n = 0, max;
	FILE *fp;
	int i, flags, nmnt;

	nmnt = vfc != NULL ? mkfb_getmntinfo(&mnt, MNT_NOWAIT) : 0;
	if ((fp = fopen("/proc/filesystems", "re")) == NULL)
		return (-1);
	max = vfc == NULL ? SIZE_MAX : *lenp / sizeof(*vfc);
	while (fgets(line, sizeof(line), fp) != NULL) {
		line[strcspn(line, "\n")] = '\0';
		flags = 0;
		if (strncmp(line, "nodev", 5) == 0)
			flags |= VFCF_SYNTHETIC;
		for (p = line; *p != '\0' && *p != '\t'; p++)
			;
		name = *p == '\t' ? p + 1 : line;
		for (i = 0; remote[i] != NULL; i++)
			if (strcmp(name, remote[i]) == 0) {
				flags &= ~VFCF_SYNTHETIC;
				flags |= VFCF_NETWORK;
			}
		if (vfc != NULL) {
			if (n == max)
				break;
			memset(&vfc[n], 0, sizeof(vfc[n]));
			(void)strlcpy(vfc[n].vfc_name, name,
			    sizeof(vfc[n].vfc_name));
			vfc[n].vfc_typenum = (int)n + 1;
			vfc[n].vfc_flags = flags;
			for (i = 0; i < nmnt; i++)
				if (strcmp(mnt[i].f_fstypename, name) == 0)
					vfc[n].vfc_refcount++;
		}
		n++;
	}
	(void)fclose(fp);
	*lenp = n * sizeof(*vfc);
	return (0);
}

int
getvfsbyname(const char *name, struct xvfsconf *vfc)
{
	struct xvfsconf *list;
	size_t len, i;

	if (mkfb_vfsconflist(NULL, &len) == -1 ||
	    (list = malloc(len + sizeof(*list))) == NULL)
		return (-1);
	if (mkfb_vfsconflist(list, &len) == -1) {
		free(list);
		return (-1);
	}
	for (i = 0; i < len / sizeof(*list); i++)
		if (strcmp(list[i].vfc_name, name) == 0) {
			*vfc = list[i];
			free(list);
			return (0);
		}
	free(list);
	errno = ENOENT;
	return (-1);
}

int
mkfb_fhstat(const struct fhandle *fhp, struct stat *sb)
{
	(void)fhp;
	(void)sb;
	errno = EOPNOTSUPP;
	return (-1);
}

int
mkfb_getfh(const char *path, fhandle_t *fhp)
{
	(void)path;
	(void)fhp;
	errno = EOPNOTSUPP;
	return (-1);
}

#endif /* __linux__ */

/*
 * The same on NetBSD, which has statvfs(2) and getvfsstat(2) with the
 * mount point, the mounted device and the file system type, but no
 * struct statfs (see compat/include/netbsd/sys/mount.h).
 */
#ifdef __NetBSD__

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/sysctl.h>

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <sys/mount.h>

#include "bsd_native.h"

#undef statfs
#undef fstatfs
#undef getfsstat
#undef getmntinfo
#undef fhstat
#undef getfh

/*
 * NetBSD's mount flags (sys/fstypes.h), which the compatibility
 * headers replace with FreeBSD's MNT_ values, and FreeBSD's for each.
 */
static const struct {
	unsigned long	nb;
	uint64_t	fb;
} flagmap[] = {
	{ 0x00000001, MNT_RDONLY },
	{ 0x00000002, MNT_SYNCHRONOUS },
	{ 0x00000004, MNT_NOEXEC },
	{ 0x00000008, MNT_NOSUID },
	{ 0x00000020, MNT_UNION },
	{ 0x00000040, MNT_ASYNC },
	{ 0x00000080, MNT_EXRDONLY },
	{ 0x00000100, MNT_EXPORTED },
	{ 0x00000800, MNT_ACLS },
	{ 0x00001000, MNT_LOCAL },
	{ 0x00002000, MNT_QUOTA },
	{ 0x00004000, MNT_ROOTFS },
	{ 0x00100000, MNT_IGNORE },
	{ 0x00200000, MNT_NFS4ACLS },
	{ 0x04000000, MNT_NOATIME },
	{ 0x10000000, MNT_AUTOMOUNTED },
	{ 0x80000000, MNT_SOFTDEP },
};

static void
fill(struct statfs *sf, const struct statvfs *sv)
{
	size_t i;

	memset(sf, 0, sizeof(*sf));
	sf->f_version = STATFS_VERSION;
	for (i = 0; i < sizeof(flagmap) / sizeof(flagmap[0]); i++)
		if (sv->f_flag & flagmap[i].nb)
			sf->f_flags |= flagmap[i].fb;
	sf->f_bsize = sv->f_frsize ? sv->f_frsize : sv->f_bsize;
	sf->f_iosize = sv->f_iosize ? sv->f_iosize : sv->f_bsize;
	sf->f_blocks = sv->f_blocks;
	sf->f_bfree = sv->f_bfree;
	sf->f_bavail = (int64_t)sv->f_bavail;
	sf->f_files = sv->f_files;
	sf->f_ffree = (int64_t)sv->f_ffree;
	sf->f_syncwrites = sv->f_syncwrites;
	sf->f_asyncwrites = sv->f_asyncwrites;
	sf->f_syncreads = sv->f_syncreads;
	sf->f_asyncreads = sv->f_asyncreads;
	sf->f_namemax = (uint32_t)sv->f_namemax;
	sf->f_owner = sv->f_owner;
	memcpy(&sf->f_fsid, &sv->f_fsidx, sizeof(sf->f_fsid) <
	    sizeof(sv->f_fsidx) ? sizeof(sf->f_fsid) : sizeof(sv->f_fsidx));
	(void)strlcpy(sf->f_fstypename, sv->f_fstypename,
	    sizeof(sf->f_fstypename));
	(void)strlcpy(sf->f_mntfromname, sv->f_mntfromname,
	    sizeof(sf->f_mntfromname));
	(void)strlcpy(sf->f_mntonname, sv->f_mntonname,
	    sizeof(sf->f_mntonname));
}

int
mkfb_statfs(const char *path, struct statfs *buf)
{
	struct statvfs sv;

	if (statvfs(path, &sv) == -1)
		return (-1);
	fill(buf, &sv);
	return (0);
}

int
mkfb_fstatfs(int fd, struct statfs *buf)
{
	struct statvfs sv;

	if (fstatvfs(fd, &sv) == -1)
		return (-1);
	fill(buf, &sv);
	return (0);
}

int
mkfb_getfsstat(struct statfs *buf, long bufsize, int mode)
{
	struct statvfs *sv;
	int i, n;

	n = getvfsstat(NULL, 0, ST_NOWAIT);
	if (n == -1 || buf == NULL)
		return (n);
	if ((sv = calloc(n + 1, sizeof(*sv))) == NULL)
		return (-1);
	n = getvfsstat(sv, (n + 1) * sizeof(*sv),
	    mode == MNT_WAIT ? ST_WAIT : ST_NOWAIT);
	for (i = 0; i < n && i < bufsize / (long)sizeof(*buf); i++)
		fill(&buf[i], &sv[i]);
	free(sv);
	return (n == -1 ? -1 : i);
}

int
mkfb_getmntinfo(struct statfs **mntbufp, int mode)
{
	static struct statfs *mntbuf;
	static long bufsize;
	int n;

	for (;;) {
		if ((n = mkfb_getfsstat(NULL, 0, mode)) == -1)
			return (0);
		if (bufsize < (long)((n + 1) * sizeof(*mntbuf))) {
			free(mntbuf);
			bufsize = (n + 1) * sizeof(*mntbuf);
			if ((mntbuf = malloc(bufsize)) == NULL) {
				bufsize = 0;
				return (0);
			}
		}
		if ((n = mkfb_getfsstat(mntbuf, bufsize, mode)) == -1)
			return (0);
		if (n * (long)sizeof(*mntbuf) < bufsize)
			break;
	}
	*mntbufp = mntbuf;
	return (n);
}

/* File systems whose data is not on this machine. */
static const char *const remote[] = {
	"nfs", "smbfs", "coda", "puffs", NULL
};

/*
 * The file system types the kernel knows (vfs.generic.fstypes, a list
 * separated by spaces), as FreeBSD's sysctl vfs.conflist lists them,
 * with the number of mounts of each type as its reference count.
 */
int
mkfb_vfsconflist(struct xvfsconf *vfc, size_t *lenp)
{
	struct statfs *mnt;
	char *list, *name, *last;
	size_t n = 0, max;
	int i, nmnt;

	/* Read by compat/netbsd_native.c, with NetBSD's own sysctl(3). */
	if ((list = mkfb_bsd_fstypes()) == NULL)
		return (-1);
	nmnt = vfc != NULL ? mkfb_getmntinfo(&mnt, MNT_NOWAIT) : 0;
	max = vfc == NULL ? SIZE_MAX : *lenp / sizeof(*vfc);
	for (name = strtok_r(list, " ", &last); name != NULL;
	    name = strtok_r(NULL, " ", &last)) {
		if (vfc != NULL) {
			if (n == max)
				break;
			memset(&vfc[n], 0, sizeof(vfc[n]));
			(void)strlcpy(vfc[n].vfc_name, name,
			    sizeof(vfc[n].vfc_name));
			vfc[n].vfc_typenum = (int)n + 1;
			for (i = 0; remote[i] != NULL; i++)
				if (strcmp(name, remote[i]) == 0)
					vfc[n].vfc_flags |= VFCF_NETWORK;
			for (i = 0; i < nmnt; i++)
				if (strcmp(mnt[i].f_fstypename, name) == 0)
					vfc[n].vfc_refcount++;
		}
		n++;
	}
	free(list);
	*lenp = n * sizeof(*vfc);
	return (0);
}

int
getvfsbyname(const char *name, struct xvfsconf *vfc)
{
	struct xvfsconf *list;
	size_t len, i;

	if (mkfb_vfsconflist(NULL, &len) == -1 ||
	    (list = malloc(len + sizeof(*list))) == NULL)
		return (-1);
	if (mkfb_vfsconflist(list, &len) == -1) {
		free(list);
		return (-1);
	}
	for (i = 0; i < len / sizeof(*list); i++)
		if (strcmp(list[i].vfc_name, name) == 0) {
			*vfc = list[i];
			free(list);
			return (0);
		}
	free(list);
	errno = ENOENT;
	return (-1);
}

int
mkfb_fhstat(const struct fhandle *fhp, struct stat *sb)
{
	(void)fhp;
	(void)sb;
	errno = EOPNOTSUPP;
	return (-1);
}

int
mkfb_getfh(const char *path, fhandle_t *fhp)
{
	(void)path;
	(void)fhp;
	errno = EOPNOTSUPP;
	return (-1);
}

#endif /* __NetBSD__ */

/*
 * The same on OpenBSD, whose struct statfs has FreeBSD's name and
 * another layout (see compat/include/openbsd/sys/mount.h).  The host's
 * statfs(2), getfsstat(2) and vfs.generic.conf are read by
 * compat/openbsd_native.c, with OpenBSD's own headers.
 */
#ifdef __OpenBSD__

#include <sys/types.h>
#include <sys/stat.h>

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <sys/mount.h>

#include "bsd_native.h"

#undef statfs
#undef fstatfs
#undef getfsstat
#undef getmntinfo
#undef fhstat
#undef getfh

static void
fill(struct statfs *sf, const struct mkfb_bsd_fs *f)
{
	memset(sf, 0, sizeof(*sf));
	sf->f_version = STATFS_VERSION;
	sf->f_flags = f->flags;
	sf->f_bsize = f->bsize;
	sf->f_iosize = f->iosize;
	sf->f_blocks = f->blocks;
	sf->f_bfree = f->bfree;
	sf->f_bavail = f->bavail;
	sf->f_files = f->files;
	sf->f_ffree = f->ffree;
	sf->f_syncwrites = f->syncwrites;
	sf->f_asyncwrites = f->asyncwrites;
	sf->f_syncreads = f->syncreads;
	sf->f_asyncreads = f->asyncreads;
	sf->f_namemax = f->namemax;
	sf->f_owner = f->owner;
	memcpy(&sf->f_fsid, f->fsid, sizeof(sf->f_fsid));
	(void)strlcpy(sf->f_fstypename, f->fstypename,
	    sizeof(sf->f_fstypename));
	(void)strlcpy(sf->f_mntfromname, f->mntfromname,
	    sizeof(sf->f_mntfromname));
	(void)strlcpy(sf->f_mntonname, f->mntonname,
	    sizeof(sf->f_mntonname));
}

int
mkfb_statfs(const char *path, struct statfs *buf)
{
	struct mkfb_bsd_fs f;

	if (mkfb_bsd_statfs(path, -1, &f) == -1)
		return (-1);
	fill(buf, &f);
	return (0);
}

int
mkfb_fstatfs(int fd, struct statfs *buf)
{
	struct mkfb_bsd_fs f;

	if (mkfb_bsd_statfs(NULL, fd, &f) == -1)
		return (-1);
	fill(buf, &f);
	return (0);
}

int
mkfb_getfsstat(struct statfs *buf, long bufsize, int mode)
{
	struct mkfb_bsd_fs *f;
	int i, n;

	n = mkfb_bsd_getfsstat(NULL, 0, 0);
	if (n == -1 || buf == NULL)
		return (n);
	if ((f = calloc((size_t)n + 1, sizeof(*f))) == NULL)
		return (-1);
	n = mkfb_bsd_getfsstat(f, n + 1, mode == MNT_WAIT);
	for (i = 0; i < n && i < bufsize / (long)sizeof(*buf); i++)
		fill(&buf[i], &f[i]);
	free(f);
	return (n == -1 ? -1 : i);
}

int
mkfb_getmntinfo(struct statfs **mntbufp, int mode)
{
	static struct statfs *mntbuf;
	static long bufsize;
	int n;

	for (;;) {
		if ((n = mkfb_getfsstat(NULL, 0, mode)) == -1)
			return (0);
		if (bufsize < (long)((n + 1) * sizeof(*mntbuf))) {
			free(mntbuf);
			bufsize = (n + 1) * sizeof(*mntbuf);
			if ((mntbuf = malloc(bufsize)) == NULL) {
				bufsize = 0;
				return (0);
			}
		}
		if ((n = mkfb_getfsstat(mntbuf, bufsize, mode)) == -1)
			return (0);
		if (n * (long)sizeof(*mntbuf) < bufsize)
			break;
	}
	*mntbufp = mntbuf;
	return (n);
}

/*
 * The file system types the kernel knows, as FreeBSD's sysctl
 * vfs.conflist lists them.
 */
int
mkfb_vfsconflist(struct xvfsconf *vfc, size_t *lenp)
{
	char name[MFSNAMELEN];
	size_t n = 0, max;
	int i, r, refcount, network;

	max = vfc == NULL ? SIZE_MAX : *lenp / sizeof(*vfc);
	for (i = 0; n < max; i++) {
		refcount = network = 0;
		if ((r = mkfb_bsd_vfsconf(i, name, sizeof(name), &refcount,
		    &network)) == -1)
			return (-1);
		if (r == 0)
			break;
		if (name[0] == '\0')
			continue;
		if (vfc != NULL) {
			memset(&vfc[n], 0, sizeof(vfc[n]));
			(void)strlcpy(vfc[n].vfc_name, name,
			    sizeof(vfc[n].vfc_name));
			vfc[n].vfc_typenum = i;
			vfc[n].vfc_refcount = refcount;
			if (network)
				vfc[n].vfc_flags |= VFCF_NETWORK;
		}
		n++;
	}
	*lenp = n * sizeof(*vfc);
	return (0);
}

int
getvfsbyname(const char *name, struct xvfsconf *vfc)
{
	struct xvfsconf *list;
	size_t len, i;

	if (mkfb_vfsconflist(NULL, &len) == -1 ||
	    (list = malloc(len + sizeof(*list))) == NULL)
		return (-1);
	if (mkfb_vfsconflist(list, &len) == -1) {
		free(list);
		return (-1);
	}
	for (i = 0; i < len / sizeof(*list); i++)
		if (strcmp(list[i].vfc_name, name) == 0) {
			*vfc = list[i];
			free(list);
			return (0);
		}
	free(list);
	errno = ENOENT;
	return (-1);
}

int
mkfb_fhstat(const struct fhandle *fhp, struct stat *sb)
{
	(void)fhp;
	(void)sb;
	errno = EOPNOTSUPP;
	return (-1);
}

int
mkfb_getfh(const char *path, fhandle_t *fhp)
{
	(void)path;
	(void)fhp;
	errno = EOPNOTSUPP;
	return (-1);
}

#endif /* __OpenBSD__ */
