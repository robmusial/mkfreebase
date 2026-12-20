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
 * copy_file_range(2) as FreeBSD's kernel does it: holes of a regular
 * input file stay holes in the output where the output is extended.
 * Linux's copy_file_range(2) writes the holes out as zeros on some
 * file systems (tmpfs, ext4 without reflinks), and fails between two
 * file systems; macOS has no copy_file_range(2).  Where the host
 * cannot copy, the data are copied with read(2) and write(2), or
 * pread(2) and pwrite(2) when offsets are given.
 */
#include <sys/types.h>
#include <sys/stat.h>

#include <errno.h>
#include <stdlib.h>
#include <unistd.h>

#include <mkfb_config.h>

#undef copy_file_range

ssize_t	mkfb_copy_file_range(int, off_t *, int, off_t *, size_t,
	    unsigned int);

/* rw_copy: one read(2) and the write(2)s it needs. */
static ssize_t
rw_copy(int infd, off_t *inoffp, int outfd, off_t *outoffp,
    size_t len, unsigned int flags)
{
	char buf[64 * 1024];
	ssize_t nr, nw, done;
	size_t want;

	if (flags != 0) {
		errno = EINVAL;
		return (-1);
	}
	want = len < sizeof(buf) ? len : sizeof(buf);
	if (want == 0)
		return (0);
	if (inoffp != NULL)
		nr = pread(infd, buf, want, *inoffp);
	else
		nr = read(infd, buf, want);
	if (nr <= 0)
		return (nr);
	for (done = 0; done < nr; done += nw) {
		if (outoffp != NULL)
			nw = pwrite(outfd, buf + done, nr - done,
			    *outoffp + done);
		else
			nw = write(outfd, buf + done, nr - done);
		if (nw == -1) {
			if (errno == EINTR) {
				nw = 0;
				continue;
			}
			if (done == 0)
				return (-1);
			break;
		}
	}
	if (inoffp != NULL)
		*inoffp += done;
	else if (done < nr)
		(void)lseek(infd, (off_t)done - nr, SEEK_CUR);
	if (outoffp != NULL)
		*outoffp += done;
	return (done);
}

/*
 * copy_data: the host's copy_file_range(2) where it has one.  Linux's
 * fails with EXDEV between two file systems (tmpfs and btrfs), and
 * with EOPNOTSUPP or ENOSYS where a file system or the kernel lacks
 * it; FreeBSD's copies in all of these cases, so the data are copied
 * with read(2) and write(2) there.
 */
static ssize_t
copy_data(int infd, off_t *inoffp, int outfd, off_t *outoffp,
    size_t len, unsigned int flags)
{
#ifdef MKFB_HAVE_COPY_FILE_RANGE
	ssize_t n;

	n = copy_file_range(infd, inoffp, outfd, outoffp, len, flags);
	if (n != -1 || (errno != EXDEV && errno != EOPNOTSUPP &&
	    errno != ENOSYS))
		return (n);
#endif
	return (rw_copy(infd, inoffp, outfd, outoffp, len, flags));
}

/* seekto fd off whence: the offset lseek(2) finds, keeping fd's own. */
static off_t
seekto(int fd, off_t off, int whence)
{
	off_t cur, rv;
	int serrno;

	if ((cur = lseek(fd, 0, SEEK_CUR)) == -1)
		return (-1);
	rv = lseek(fd, off, whence);
	serrno = errno;
	(void)lseek(fd, cur, SEEK_SET);
	errno = serrno;
	return (rv);
}

ssize_t
mkfb_copy_file_range(int infd, off_t *inoffp, int outfd, off_t *outoffp,
    size_t len, unsigned int flags)
{
	struct stat isb, osb;
	off_t in, out, next;
	size_t n;

	if (flags != 0 || len == 0 || fstat(infd, &isb) != 0 ||
	    fstat(outfd, &osb) != 0 || !S_ISREG(isb.st_mode) ||
	    !S_ISREG(osb.st_mode))
		return (copy_data(infd, inoffp, outfd, outoffp, len, flags));
	/*
	 * A regular file of size 0 can have data: the files of Linux's
	 * procfs do.  FreeBSD's kernel copies until the end of the
	 * file, whatever its size says, and read(2) does the same; the
	 * host's copy_file_range(2) has copied nothing from such files
	 * in some versions of Linux.
	 */
	if (isb.st_size == 0)
		return (rw_copy(infd, inoffp, outfd, outoffp, len, flags));
	in = inoffp != NULL ? *inoffp : lseek(infd, 0, SEEK_CUR);
	out = outoffp != NULL ? *outoffp : lseek(outfd, 0, SEEK_CUR);
	if (in == -1 || out == -1 || in < 0 || out < 0)
		return (copy_data(infd, inoffp, outfd, outoffp, len, flags));
	if (in >= isb.st_size)
		return (0);
	if ((next = seekto(infd, in, SEEK_DATA)) == -1) {
		if (errno != ENXIO)
			return (copy_data(infd, inoffp, outfd, outoffp, len,
			    flags));
		next = isb.st_size;
	}
	if (next > in) {
		/*
		 * A hole.  Past the end of the output it stays a hole;
		 * over existing output it is written as zeros.
		 */
		n = (size_t)(next - in) < len ? (size_t)(next - in) : len;
		if (out < osb.st_size)
			return (copy_data(infd, inoffp, outfd, outoffp,
			    (size_t)(osb.st_size - out) < n ?
			    (size_t)(osb.st_size - out) : n, flags));
		if (ftruncate(outfd, out + (off_t)n) != 0)
			return (-1);
		if (inoffp != NULL)
			*inoffp = in + (off_t)n;
		else if (lseek(infd, in + (off_t)n, SEEK_SET) == -1)
			return (-1);
		if (outoffp != NULL)
			*outoffp = out + (off_t)n;
		else if (lseek(outfd, out + (off_t)n, SEEK_SET) == -1)
			return (-1);
		return ((ssize_t)n);
	}
	/* Data, up to the next hole. */
	if ((next = seekto(infd, in, SEEK_HOLE)) == -1 || next <= in)
		next = isb.st_size;
	n = (size_t)(next - in) < len ? (size_t)(next - in) : len;
	return (copy_data(infd, inoffp, outfd, outoffp, n, flags));
}
