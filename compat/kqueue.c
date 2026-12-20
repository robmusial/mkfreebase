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
 * kqueue(2) and kevent(2) on Linux, for the filters FreeBSD's portable
 * programs use on files (tail -f):
 *
 *  - EVFILT_READ on a regular file: ready when the file's size differs
 *    from the descriptor's offset; data is the difference, negative
 *    when the file shrank, as FreeBSD's vnode filter reports it.
 *  - EVFILT_READ and EVFILT_WRITE on other descriptors (pipes,
 *    sockets, terminals): through epoll(7); data is FIONREAD's count.
 *  - EVFILT_VNODE: through inotify(7), for NOTE_DELETE (the last link
 *    is gone), NOTE_RENAME, NOTE_WRITE, NOTE_EXTEND, NOTE_ATTRIB and
 *    NOTE_LINK.
 *
 * Other filters fail with ENOSYS, so that programs take their way
 * without kqueue.  The descriptor kqueue() returns is an epoll
 * descriptor; the registrations are kept here, in memory.
 */
#ifdef __linux__

#include <sys/types.h>
#include <sys/epoll.h>
#include <sys/event.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <sys/stat.h>

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

struct knote {
	uintptr_t	ident;
	short		filter;
	unsigned short	flags;
	unsigned int	fflags;
	void		*udata;
	int		wd;		/* inotify watch, or -1 */
	int		isfile;		/* EVFILT_READ on a regular file */
	unsigned int	pending;	/* NOTE_* seen, not yet returned */
	int		ready;		/* epoll reported it */
	int		eof;		/* with an error or a hangup */
};

struct kq {
	int		epfd;
	int		infd;		/* inotify descriptor, or -1 */
	struct knote	*kn;
	int		nkn;
};

static struct kq *kqs;
static int nkqs;

static struct kq *
findkq(int fd)
{
	int i;

	for (i = 0; i < nkqs; i++)
		if (kqs[i].epfd == fd)
			return (&kqs[i]);
	errno = EBADF;
	return (NULL);
}

int
kqueue(void)
{
	struct kq *n;
	int fd;

	if ((fd = epoll_create1(EPOLL_CLOEXEC)) == -1)
		return (-1);
	/*
	 * A descriptor number reused after close(2) of an old queue: the
	 * old queue's inotify descriptor, which only this file knows, is
	 * still open.
	 */
	if ((n = findkq(fd)) != NULL) {
		if (n->infd != -1)
			(void)close(n->infd);
		free(n->kn);
		*n = kqs[--nkqs];
	}
	if ((n = realloc(kqs, (nkqs + 1) * sizeof(*kqs))) == NULL) {
		(void)close(fd);
		return (-1);
	}
	kqs = n;
	kqs[nkqs].epfd = fd;
	kqs[nkqs].infd = -1;
	kqs[nkqs].kn = NULL;
	kqs[nkqs].nkn = 0;
	nkqs++;
	return (fd);
}

static struct knote *
findkn(struct kq *q, uintptr_t ident, short filter)
{
	int i;

	for (i = 0; i < q->nkn; i++)
		if (q->kn[i].ident == ident && q->kn[i].filter == filter)
			return (&q->kn[i]);
	return (NULL);
}

static int
epollset(struct kq *q, int fd)
{
	struct epoll_event ee;
	struct knote *r, *w;

	r = findkn(q, (uintptr_t)fd, EVFILT_READ);
	w = findkn(q, (uintptr_t)fd, EVFILT_WRITE);
	memset(&ee, 0, sizeof(ee));
	ee.data.fd = fd;
	if (r != NULL && !r->isfile)
		ee.events |= EPOLLIN;
	if (w != NULL)
		ee.events |= EPOLLOUT;
	if (ee.events == 0) {
		(void)epoll_ctl(q->epfd, EPOLL_CTL_DEL, fd, NULL);
		return (0);
	}
	if (epoll_ctl(q->epfd, EPOLL_CTL_MOD, fd, &ee) == 0)
		return (0);
	return (epoll_ctl(q->epfd, EPOLL_CTL_ADD, fd, &ee));
}

static int
watch(struct kq *q, int fd)
{
	struct epoll_event ee;
	char path[64];

	if (q->infd == -1) {
		if ((q->infd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC)) == -1)
			return (-1);
		memset(&ee, 0, sizeof(ee));
		ee.events = EPOLLIN;
		ee.data.fd = q->infd;
		if (epoll_ctl(q->epfd, EPOLL_CTL_ADD, q->infd, &ee) == -1)
			return (-1);
	}
	(void)snprintf(path, sizeof(path), "/proc/self/fd/%d", fd);
	return (inotify_add_watch(q->infd, path, IN_MODIFY | IN_ATTRIB |
	    IN_MOVE_SELF | IN_DELETE_SELF | IN_CLOSE_WRITE));
}

static void
delkn(struct kq *q, struct knote *k)
{
	int fd, i, wd;

	fd = (int)k->ident;
	wd = k->wd;
	*k = q->kn[--q->nkn];
	if (wd != -1) {
		for (i = 0; i < q->nkn; i++)
			if (q->kn[i].wd == wd)
				break;
		if (i == q->nkn)
			(void)inotify_rm_watch(q->infd, wd);
	}
	(void)epollset(q, fd);
}

static int
change(struct kq *q, const struct kevent *c)
{
	struct knote *k, *n;
	struct stat sb;
	int fd;

	fd = (int)c->ident;
	if (c->filter != EVFILT_READ && c->filter != EVFILT_WRITE &&
	    c->filter != EVFILT_VNODE) {
		errno = ENOSYS;
		return (-1);
	}
	k = findkn(q, c->ident, c->filter);
	if (c->flags & EV_DELETE) {
		if (k == NULL) {
			errno = ENOENT;
			return (-1);
		}
		delkn(q, k);
		return (0);
	}
	if (k == NULL) {
		if ((c->flags & EV_ADD) == 0) {
			errno = ENOENT;
			return (-1);
		}
		if (fstat(fd, &sb) == -1)
			return (-1);
		if ((n = realloc(q->kn, (q->nkn + 1) * sizeof(*n))) == NULL)
			return (-1);
		q->kn = n;
		k = &q->kn[q->nkn++];
		memset(k, 0, sizeof(*k));
		k->ident = c->ident;
		k->filter = c->filter;
		k->wd = -1;
		k->isfile = c->filter == EVFILT_READ && S_ISREG(sb.st_mode);
		if (c->filter == EVFILT_VNODE || k->isfile) {
			if ((k->wd = watch(q, fd)) == -1) {
				q->nkn--;
				return (-1);
			}
		}
	}
	k->flags = c->flags & ~(EV_ADD | EV_DELETE);
	k->fflags = c->fflags;
	k->udata = c->udata;
	if (c->flags & EV_DISABLE)
		k->flags |= EV_DISABLE;
	if (c->flags & EV_ENABLE)
		k->flags &= ~EV_DISABLE;
	return (epollset(q, fd));
}

/* drain: read the inotify events and mark the knotes they concern. */
static void
drain(struct kq *q)
{
	char buf[4096] __attribute__((__aligned__(__alignof__(
	    struct inotify_event))));
	const struct inotify_event *ie;
	struct stat sb;
	ssize_t len;
	char *p;
	int i;
	unsigned int note;

	if (q->infd == -1)
		return;
	while ((len = read(q->infd, buf, sizeof(buf))) > 0) {
		for (p = buf; p < buf + len; p += sizeof(*ie) + ie->len) {
			ie = (const struct inotify_event *)(void *)p;
			for (i = 0; i < q->nkn; i++) {
				if (q->kn[i].wd != ie->wd ||
				    q->kn[i].filter != EVFILT_VNODE)
					continue;
				note = 0;
				if (ie->mask & IN_MODIFY)
					note |= NOTE_WRITE | NOTE_EXTEND;
				if (ie->mask & IN_MOVE_SELF)
					note |= NOTE_RENAME;
				if (ie->mask & IN_DELETE_SELF)
					note |= NOTE_DELETE;
				if (ie->mask & IN_ATTRIB) {
					note |= NOTE_ATTRIB;
					if (fstat((int)q->kn[i].ident,
					    &sb) == 0 && sb.st_nlink == 0)
						note |= NOTE_DELETE;
					else
						note |= NOTE_LINK;
				}
				q->kn[i].pending |= note & q->kn[i].fflags;
			}
		}
	}
}

/* collect: fill events with the knotes that are ready. */
static int
collect(struct kq *q, struct kevent *ev, int nev)
{
	struct knote *k;
	struct stat sb;
	off_t pos;
	int i, n, avail;

	drain(q);
	for (i = n = 0; i < q->nkn && n < nev; i++) {
		k = &q->kn[i];
		if (k->flags & EV_DISABLE)
			continue;
		memset(&ev[n], 0, sizeof(ev[n]));
		ev[n].ident = k->ident;
		ev[n].filter = k->filter;
		ev[n].flags = k->flags & (EV_CLEAR | EV_ONESHOT);
		ev[n].udata = k->udata;
		if (k->filter == EVFILT_VNODE) {
			if (k->pending == 0)
				continue;
			ev[n].fflags = k->pending;
			k->pending = 0;
		} else if (k->isfile) {
			if (fstat((int)k->ident, &sb) == -1 ||
			    (pos = lseek((int)k->ident, 0, SEEK_CUR)) == -1 ||
			    sb.st_size == pos)
				continue;
			ev[n].data = sb.st_size - pos;
		} else {
			if (!k->ready)
				continue;
			k->ready = 0;
			if (k->eof)
				ev[n].flags |= EV_EOF;
			k->eof = 0;
			if (k->filter == EVFILT_READ &&
			    ioctl((int)k->ident, FIONREAD, &avail) == 0)
				ev[n].data = avail;
		}
		n++;
		if (k->flags & EV_ONESHOT) {
			delkn(q, k);
			i--;
		}
	}
	return (n);
}

int
kevent(int kqfd, const struct kevent *changes, int nchanges,
    struct kevent *events, int nevents, const struct timespec *timeout)
{
	struct epoll_event ee[16];
	struct timespec now, end;
	struct knote *k;
	struct kq *q;
	long long left;
	int i, j, n, ms;

	if ((q = findkq(kqfd)) == NULL)
		return (-1);
	for (i = 0; i < nchanges; i++)
		if (change(q, &changes[i]) == -1)
			return (-1);
	if (nevents <= 0)
		return (0);
	if (timeout != NULL) {
		(void)clock_gettime(CLOCK_MONOTONIC, &end);
		end.tv_sec += timeout->tv_sec;
		end.tv_nsec += timeout->tv_nsec;
		if (end.tv_nsec >= 1000000000) {
			end.tv_sec++;
			end.tv_nsec -= 1000000000;
		}
	}
	for (;;) {
		if ((n = collect(q, events, nevents)) > 0)
			return (n);
		ms = -1;
		if (timeout != NULL) {
			(void)clock_gettime(CLOCK_MONOTONIC, &now);
			if (now.tv_sec > end.tv_sec || (now.tv_sec ==
			    end.tv_sec && now.tv_nsec >= end.tv_nsec))
				return (0);
			left = (long long)(end.tv_sec - now.tv_sec) * 1000 +
			    (end.tv_nsec - now.tv_nsec) / 1000000 + 1;
			ms = left > INT_MAX ? INT_MAX : (int)left;
		}
		if ((n = epoll_wait(q->epfd, ee, 16, ms)) == -1)
			return (-1);
		for (i = 0; i < n; i++) {
			if (ee[i].data.fd == q->infd)
				continue;
			for (j = 0; j < q->nkn; j++) {
				k = &q->kn[j];
				if ((int)k->ident != ee[i].data.fd ||
				    k->isfile || k->filter == EVFILT_VNODE)
					continue;
				/*
				 * epoll reports an error or a hangup
				 * whatever was asked for, and goes on
				 * reporting it: both filters are ready
				 * then, as kqueue returns them with
				 * EV_EOF, or this loop would not sleep.
				 */
				if (ee[i].events & (EPOLLERR | EPOLLHUP))
					k->ready = k->eof = 1;
				else if ((k->filter == EVFILT_READ &&
				    (ee[i].events & EPOLLIN)) ||
				    (k->filter == EVFILT_WRITE &&
				    (ee[i].events & EPOLLOUT)))
					k->ready = 1;
			}
		}
	}
}

#endif /* __linux__ */
