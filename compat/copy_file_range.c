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
 * copy_file_range(2) where the host lacks it (macOS), with read(2) and
 * write(2), or pread(2) and pwrite(2) when offsets are given.
 */
#include <sys/types.h>

#include <errno.h>
#include <stdlib.h>
#include <unistd.h>

#include <mkfb_config.h>

#ifndef MKFB_HAVE_COPY_FILE_RANGE

ssize_t
copy_file_range(int infd, off_t *inoffp, int outfd, off_t *outoffp,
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

#endif /* !MKFB_HAVE_COPY_FILE_RANGE */
