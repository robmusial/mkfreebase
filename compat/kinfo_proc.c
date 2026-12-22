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
 * FreeBSD's struct kinfo_proc (compat/include/common/sys/user.h) from
 * the host's process information, for the sysctl kern.proc and for
 * libkvm's process calls (compat/kvm.c): /proc on Linux, macOS's own
 * kern.proc and proc_pidinfo(3) on macOS.
 *
 * What the host does not report is left as FreeBSD's kernel leaves it
 * for a process without it: no jail (ki_jid 0), the login class
 * "default", no lock or wait channel address.  The process states map
 * to FreeBSD's: running to SRUN, sleeping to SSLEEP (interruptible,
 * TDF_SINTR, or not: Linux's D), stopped to SSTOP, zombie to SZOMB.
 * ki_pctcpu is the process's CPU time over its lifetime, given so that
 * ps(1)'s decay formula, with kern.ccpu, yields that average.
 * Threads are not reported one by one (KERN_PROC_INC_THREAD).
 */
#include <sys/types.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/sysctl.h>
#include <sys/proc.h>
#include <sys/user.h>

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <fcntl.h>
#include <pwd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#ifdef __APPLE__
#include <libproc.h>
#endif

#undef sysctl
#undef sysctlbyname

/* FreeBSD's kern.fscale and kern.ccpu (exp(-1/20) in fixed point). */
#define	MKFB_FSHIFT	11
#define	MKFB_FSCALE	(1 << MKFB_FSHIFT)
#define	MKFB_CCPU	1948

#ifndef NODEV
#define	NODEV		((dev_t)-1)
#endif

struct kinfo_proc *mkfb_kinfo_procs(int, int, size_t *);
char	**mkfb_proc_strings(pid_t, int, int);
int	mkfb_sysctl_kern_proc(const int *, u_int, void *, size_t *);

/* x to the power n, for ps's decay of ki_pctcpu, without libm. */
static double
ipow(double x, unsigned long n)
{
	double r = 1.0;

	while (n > 0) {
		if (n & 1)
			r *= x;
		x *= x;
		n >>= 1;
	}
	return (r);
}

/*
 * ki_pctcpu and ki_swtime for a process that has used cpu seconds of
 * CPU time in its life of age seconds.
 */
static void
setpct(struct kinfo_proc *kp, double cpu, double age)
{
	double avg, decay;

	if (age < 1.0)
		age = 1.0;
	avg = cpu / age;
	kp->ki_swtime = (u_int)age;
	decay = 1.0 - ipow((double)MKFB_CCPU / MKFB_FSCALE, kp->ki_swtime);
	kp->ki_pctcpu = (fixpt_t)(avg * decay * MKFB_FSCALE);
}

static int
want(const struct kinfo_proc *kp, int op, int arg)
{

	switch (op & ~KERN_PROC_INC_THREAD) {
	case KERN_PROC_ALL:
	case KERN_PROC_PROC:
		return (1);
	case KERN_PROC_PID:
		return (kp->ki_pid == arg);
	case KERN_PROC_PGRP:
		return (kp->ki_pgid == arg);
	case KERN_PROC_SESSION:
		return (kp->ki_sid == arg);
	case KERN_PROC_TTY:
		return ((kp->ki_flag & P_CONTROLT) != 0 &&
		    (dev_t)kp->ki_tdev == (dev_t)arg);
	case KERN_PROC_UID:
		return (kp->ki_uid == (uid_t)arg);
	case KERN_PROC_RUID:
		return (kp->ki_ruid == (uid_t)arg);
	case KERN_PROC_RGID:
		return (kp->ki_rgid == (gid_t)arg);
	case KERN_PROC_GID:
		return (kp->ki_groups[0] == (gid_t)arg);
	default:
		return (0);
	}
}

static void
setlogin_name(struct kinfo_proc *kp, uid_t uid)
{
	struct passwd *pw;

	if ((pw = getpwuid(uid)) != NULL)
		(void)strlcpy(kp->ki_login, pw->pw_name, sizeof(kp->ki_login));
}

#ifdef __linux__

static long	hz;
static time_t	boottime;

static int
readfile(const char *path, char *buf, size_t size, size_t *lenp)
{
	ssize_t n;
	size_t len = 0;
	int fd;

	if ((fd = open(path, O_RDONLY | O_CLOEXEC)) == -1)
		return (-1);
	while (len < size - 1 &&
	    (n = read(fd, buf + len, size - 1 - len)) > 0)
		len += (size_t)n;
	(void)close(fd);
	buf[len] = '\0';
	if (lenp != NULL)
		*lenp = len;
	return (0);
}

static void
init_linux(void)
{
	char buf[8192], *p;

	if (hz != 0)
		return;
	hz = sysconf(_SC_CLK_TCK);
	if (hz <= 0)
		hz = 100;
	if (readfile("/proc/stat", buf, sizeof(buf), NULL) == 0 &&
	    (p = strstr(buf, "\nbtime ")) != NULL)
		boottime = (time_t)strtoll(p + 7, NULL, 10);
}

/* A signal mask in /proc/PID/status: hexadecimal, bit n-1 for signal n. */
static void
setmask(sigset_t *set, const char *hex)
{
	unsigned long long m;
	int sig;

	sigemptyset(set);
	m = strtoull(hex, NULL, 16);
	for (sig = 1; sig <= 64 && sig < NSIG; sig++)
		if (m & (1ULL << (sig - 1)))
			(void)sigaddset(set, sig);
}

/* Linux's encoding of a device number in /proc/PID/stat's tty_nr. */
static uint64_t
ttydev(unsigned long nr)
{
	unsigned int maj, min;

	if (nr == 0)
		return ((uint64_t)NODEV);
	maj = (nr >> 8) & 0xfff;
	min = (nr & 0xff) | ((nr >> 12) & 0xfff00);
	return ((uint64_t)makedev(maj, min));
}

/*
 * execname: FreeBSD names a process (p_comm) after the file it
 * executes, found by following symbolic links, and a script after its
 * interpreter; Linux's comm is the last component of the path given
 * to execve(2), and a program can change it.  The name of
 * /proc/PID/exe is FreeBSD's; where it cannot be read (another user's
 * process), Linux's comm stays.
 */
static void
execname(pid_t pid, char *comm, size_t len)
{
	char path[64], exe[PATH_MAX], *p;
	ssize_t n;

	(void)snprintf(path, sizeof(path), "/proc/%d/exe", (int)pid);
	if ((n = readlink(path, exe, sizeof(exe) - 1)) <= 0)
		return;
	exe[n] = '\0';
	/* The file was removed after exec. */
	if (n > 10 && strcmp(exe + n - 10, " (deleted)") == 0)
		exe[n - 10] = '\0';
	if ((p = strrchr(exe, '/')) == NULL || p[1] == '\0')
		return;
	(void)strlcpy(comm, p + 1, len);
}

static int
fill_linux(pid_t pid, struct kinfo_proc *kp)
{
	char path[64], buf[8192], *p, *q, *line, *f[64];
	unsigned long long ut, st, cut, cst, start, vsize;
	unsigned long flags, ttynr;
	long rss, prio, nice;
	struct timespec now;
	double age;
	int i, n, policy, cpu;
	char state;

	(void)snprintf(path, sizeof(path), "/proc/%d/stat", (int)pid);
	if (readfile(path, buf, sizeof(buf), NULL) == -1)
		return (-1);
	/* pid (comm) state ...: comm may hold spaces and parentheses. */
	if ((p = strchr(buf, '(')) == NULL || (q = strrchr(buf, ')')) == NULL)
		return (-1);
	memset(kp, 0, sizeof(*kp));
	kp->ki_structsize = sizeof(*kp);
	kp->ki_pid = pid;
	*q = '\0';
	(void)strlcpy(kp->ki_comm, p + 1, sizeof(kp->ki_comm));
	(void)strlcpy(kp->ki_tdname, p + 1, sizeof(kp->ki_tdname));
	n = 0;
	for (p = q + 2; n < (int)nitems(f) && (f[n] = strsep(&p, " ")) != NULL;
	    n++)
		;
	if (n < 39)
		return (-1);
	/* f[0] is field 3 of proc(5), the state. */
	state = f[0][0];
	kp->ki_ppid = atoi(f[1]);
	kp->ki_pgid = atoi(f[2]);
	kp->ki_sid = atoi(f[3]);
	ttynr = strtoul(f[4], NULL, 10);
	kp->ki_tpgid = atoi(f[5]);
	flags = strtoul(f[6], NULL, 10);
	kp->ki_rusage.ru_minflt = strtol(f[7], NULL, 10);
	kp->ki_rusage_ch.ru_minflt = strtol(f[8], NULL, 10);
	kp->ki_rusage.ru_majflt = strtol(f[9], NULL, 10);
	kp->ki_rusage_ch.ru_majflt = strtol(f[10], NULL, 10);
	ut = strtoull(f[11], NULL, 10);
	st = strtoull(f[12], NULL, 10);
	cut = strtoull(f[13], NULL, 10);
	cst = strtoull(f[14], NULL, 10);
	prio = strtol(f[15], NULL, 10);
	nice = strtol(f[16], NULL, 10);
	kp->ki_numthreads = atoi(f[17]);
	start = strtoull(f[19], NULL, 10);
	vsize = strtoull(f[20], NULL, 10);
	rss = strtol(f[21], NULL, 10);
	cpu = atoi(f[36]);
	policy = n > 38 ? atoi(f[38]) : 0;

	kp->ki_tid = pid;
	kp->ki_nice = (signed char)nice;
	kp->ki_size = (vm_size_t)vsize;
	kp->ki_rssize = rss;
	kp->ki_lastcpu = kp->ki_lastcpu_old = cpu;
	kp->ki_oncpu = state == 'R' ? cpu : -1;
	kp->ki_oncpu_old = (u_char)kp->ki_oncpu;
	kp->ki_flag = P_INMEM;
	kp->ki_sflag = PS_INMEM;
	kp->ki_tdev = ttydev(ttynr);
	kp->ki_tdev_freebsd11 = (uint32_t)kp->ki_tdev;
	if (ttynr != 0) {
		kp->ki_flag |= P_CONTROLT;
		kp->ki_kiflag |= KI_CTTY;
		kp->ki_tsid = kp->ki_sid;
		/* A terminal with no foreground group: FreeBSD's NO_PID. */
		if (kp->ki_tpgid == -1)
			kp->ki_tpgid = 100000;
	} else
		/* No controlling terminal: FreeBSD leaves it 0. */
		kp->ki_tpgid = 0;
	if (kp->ki_sid == pid)
		kp->ki_kiflag |= KI_SLEADER;
	/* PF_KTHREAD: a kernel thread, a system process on FreeBSD. */
	if (flags & 0x00200000)
		kp->ki_flag |= P_SYSTEM | P_KPROC;
	else
		execname(pid, kp->ki_comm, sizeof(kp->ki_comm));
	switch (state) {
	case 'R':
		kp->ki_stat = SRUN;
		break;
	case 'D':
		kp->ki_stat = SSLEEP;
		break;
	case 'T':
	case 't':
		kp->ki_stat = SSTOP;
		break;
	case 'Z':
	case 'X':
	case 'x':
		kp->ki_stat = SZOMB;
		break;
	default:
		kp->ki_stat = SSLEEP;
		kp->ki_tdflags |= TDF_SINTR;
		break;
	}
	switch (policy) {
	case 1:		/* SCHED_FIFO */
		kp->ki_pri.pri_class = PRI_FIFO;
		break;
	case 2:		/* SCHED_RR */
		kp->ki_pri.pri_class = PRI_REALTIME;
		break;
	case 5:		/* SCHED_IDLE */
		kp->ki_pri.pri_class = PRI_IDLE;
		break;
	default:
		kp->ki_pri.pri_class = PRI_TIMESHARE;
		break;
	}
	if (kp->ki_pri.pri_class == PRI_TIMESHARE ||
	    kp->ki_pri.pri_class == PRI_IDLE)
		/* Linux's 0 to 39 for nice -20 to 19. */
		kp->ki_pri.pri_level = (u_char)(PRI_MIN_TIMESHARE + 32 + prio);
	else
		/* Linux's -2 to -100 for real-time priorities 1 to 99. */
		kp->ki_pri.pri_level = (u_char)(PRI_MIN_REALTIME +
		    (prio < -100 ? 0 : (100 + prio) * 31 / 99));
	kp->ki_pri.pri_native = kp->ki_pri.pri_level;
	kp->ki_pri.pri_user = kp->ki_pri.pri_level;

	init_linux();
	kp->ki_start.tv_sec = boottime + (time_t)(start / (unsigned long long)hz);
	kp->ki_start.tv_usec = (suseconds_t)((start % (unsigned long long)hz) *
	    1000000 / (unsigned long long)hz);
	kp->ki_runtime = (ut + st) * 1000000ULL / (unsigned long long)hz;
	kp->ki_rusage.ru_utime.tv_sec = (time_t)(ut / (unsigned long long)hz);
	kp->ki_rusage.ru_utime.tv_usec = (suseconds_t)(ut % (unsigned long long)hz *
	    1000000 / (unsigned long long)hz);
	kp->ki_rusage.ru_stime.tv_sec = (time_t)(st / (unsigned long long)hz);
	kp->ki_rusage.ru_stime.tv_usec = (suseconds_t)(st % (unsigned long long)hz *
	    1000000 / (unsigned long long)hz);
	kp->ki_rusage_ch.ru_utime.tv_sec = (time_t)(cut / (unsigned long long)hz);
	kp->ki_rusage_ch.ru_stime.tv_sec = (time_t)(cst / (unsigned long long)hz);
	kp->ki_childtime.tv_sec = (time_t)((cut + cst) / (unsigned long long)hz);
	kp->ki_childtime.tv_usec = (suseconds_t)((cut + cst) %
	    (unsigned long long)hz * 1000000 / (unsigned long long)hz);
	(void)clock_gettime(CLOCK_REALTIME, &now);
	age = (double)now.tv_sec - (double)kp->ki_start.tv_sec;
	setpct(kp, (double)(ut + st) / (double)hz, age);

	(void)snprintf(path, sizeof(path), "/proc/%d/status", (int)pid);
	if (readfile(path, buf, sizeof(buf), NULL) == 0) {
		p = buf;
		while ((line = strsep(&p, "\n")) != NULL) {
			if (strncmp(line, "Uid:", 4) == 0) {
				(void)sscanf(line + 4, "%u %u %u", &kp->ki_ruid,
				    &kp->ki_uid, &kp->ki_svuid);
			} else if (strncmp(line, "Gid:", 4) == 0) {
				gid_t egid = 0;

				(void)sscanf(line + 4, "%u %u %u", &kp->ki_rgid,
				    &egid, &kp->ki_svgid);
				kp->ki_groups[0] = egid;
				if (kp->ki_ngroups == 0)
					kp->ki_ngroups = 1;
			} else if (strncmp(line, "Groups:", 7) == 0) {
				char *g = line + 7, *e;
				unsigned long v;

				i = 1;
				for (;;) {
					while (*g == ' ' || *g == '\t')
						g++;
					if (*g == '\0')
						break;
					v = strtoul(g, &e, 10);
					if (e == g)
						break;
					g = e;
					if (i < KI_NGROUPS)
						kp->ki_groups[i++] = (gid_t)v;
					else
						kp->ki_cr_flags |=
						    KI_CRF_GRP_OVERFLOW;
				}
				kp->ki_ngroups = (short)i;
			} else if (strncmp(line, "SigPnd:", 7) == 0) {
				setmask(&kp->ki_siglist, line + 7);
			} else if (strncmp(line, "SigBlk:", 7) == 0) {
				setmask(&kp->ki_sigmask, line + 7);
			} else if (strncmp(line, "SigIgn:", 7) == 0) {
				setmask(&kp->ki_sigignore, line + 7);
			} else if (strncmp(line, "SigCgt:", 7) == 0) {
				setmask(&kp->ki_sigcatch, line + 7);
			} else if (strncmp(line, "TracerPid:", 10) == 0) {
				kp->ki_tracer = atoi(line + 10);
				if (kp->ki_tracer != 0)
					kp->ki_flag |= P_TRACED;
			} else if (strncmp(line, "VmExe:", 6) == 0) {
				kp->ki_tsize = strtol(line + 6, NULL, 10) *
				    1024 / getpagesize();
			} else if (strncmp(line, "VmData:", 7) == 0) {
				kp->ki_dsize = strtol(line + 7, NULL, 10) *
				    1024 / getpagesize();
			} else if (strncmp(line, "VmStk:", 6) == 0) {
				kp->ki_ssize = strtol(line + 6, NULL, 10) *
				    1024 / getpagesize();
			} else if (strncmp(line, "voluntary_ctxt_switches:",
			    24) == 0) {
				kp->ki_rusage.ru_nvcsw =
				    strtol(line + 24, NULL, 10);
			} else if (strncmp(line, "nonvoluntary_ctxt_switches:",
			    27) == 0) {
				kp->ki_rusage.ru_nivcsw =
				    strtol(line + 27, NULL, 10);
			}
		}
	}

	/* The wait channel: the kernel function the process sleeps in. */
	if (kp->ki_stat == SSLEEP) {
		(void)snprintf(path, sizeof(path), "/proc/%d/wchan", (int)pid);
		if (readfile(path, buf, sizeof(buf), NULL) == 0 &&
		    strcmp(buf, "0") != 0)
			(void)strlcpy(kp->ki_wmesg, buf, sizeof(kp->ki_wmesg));
	}

	/* The login name: the audit login user, as setlogin(2)'s. */
	(void)snprintf(path, sizeof(path), "/proc/%d/loginuid", (int)pid);
	if (readfile(path, buf, sizeof(buf), NULL) == 0) {
		unsigned long luid = strtoul(buf, NULL, 10);

		if (luid != 4294967295UL)
			setlogin_name(kp, (uid_t)luid);
	}

	(void)strlcpy(kp->ki_emul, "Linux ELF64", sizeof(kp->ki_emul));
	(void)strlcpy(kp->ki_loginclass, "default", sizeof(kp->ki_loginclass));
	return (0);
}

struct kinfo_proc *
mkfb_kinfo_procs(int op, int arg, size_t *countp)
{
	struct kinfo_proc *kp = NULL, *nkp, one;
	size_t n = 0, max = 0;
	struct dirent *de;
	DIR *dir;
	char *end;
	long pid;

	if ((op & ~KERN_PROC_INC_THREAD) == KERN_PROC_PID) {
		if (fill_linux((pid_t)arg, &one) == -1) {
			*countp = 0;
			return (calloc(1, sizeof(*kp)));
		}
		if ((kp = malloc(sizeof(*kp))) == NULL)
			return (NULL);
		*kp = one;
		*countp = 1;
		return (kp);
	}
	if ((dir = opendir("/proc")) == NULL)
		return (NULL);
	while ((de = readdir(dir)) != NULL) {
		pid = strtol(de->d_name, &end, 10);
		if (*end != '\0' || pid <= 0)
			continue;
		if (fill_linux((pid_t)pid, &one) == -1 || !want(&one, op, arg))
			continue;
		if (n == max) {
			max = max == 0 ? 256 : max * 2;
			if ((nkp = reallocarray(kp, max, sizeof(*kp))) == NULL) {
				free(kp);
				(void)closedir(dir);
				return (NULL);
			}
			kp = nkp;
		}
		kp[n++] = one;
	}
	(void)closedir(dir);
	if (kp == NULL && (kp = calloc(1, sizeof(*kp))) == NULL)
		return (NULL);
	*countp = n;
	return (kp);
}

/*
 * The arguments (KERN_PROC_ARGS) or the environment (KERN_PROC_ENV)
 * of a process as a NULL-terminated vector of at most nchr bytes (0:
 * no limit), or NULL.
 */
char **
mkfb_proc_strings(pid_t pid, int what, int nchr)
{
	char path[64], *buf, **v, *s;
	size_t len, i, n;
	int fd;
	ssize_t r;
	size_t cap = 65536;

	(void)snprintf(path, sizeof(path), "/proc/%d/%s", (int)pid,
	    what == KERN_PROC_ENV ? "environ" : "cmdline");
	if ((fd = open(path, O_RDONLY | O_CLOEXEC)) == -1)
		return (NULL);
	if ((buf = malloc(cap + 1)) == NULL) {
		(void)close(fd);
		return (NULL);
	}
	len = 0;
	while ((r = read(fd, buf + len, cap - len)) > 0) {
		len += (size_t)r;
		if (len == cap) {
			char *nb;

			if (cap >= (size_t)16 * 1024 * 1024)
				break;
			cap *= 2;
			if ((nb = realloc(buf, cap + 1)) == NULL)
				break;
			buf = nb;
		}
	}
	(void)close(fd);
	if (len == 0) {
		free(buf);
		return (NULL);
	}
	if (nchr > 0 && len > (size_t)nchr)
		len = (size_t)nchr;
	if (buf[len - 1] != '\0')
		buf[len++] = '\0';
	for (n = 0, i = 0; i < len; i++)
		if (buf[i] == '\0')
			n++;
	/* The vector and the strings in one allocation, freed at once. */
	if ((v = malloc((n + 1) * sizeof(*v) + len)) == NULL) {
		free(buf);
		return (NULL);
	}
	s = (char *)(v + n + 1);
	memcpy(s, buf, len);
	free(buf);
	for (i = 0; i < n; i++) {
		v[i] = s;
		s += strlen(s) + 1;
	}
	v[n] = NULL;
	return (v);
}

static int
pathname(pid_t pid, void *oldp, size_t *oldlenp)
{
	char path[64], buf[PATH_MAX];
	ssize_t n;

	(void)snprintf(path, sizeof(path), "/proc/%d/exe", (int)pid);
	if ((n = readlink(path, buf, sizeof(buf) - 1)) == -1)
		return (-1);
	buf[n] = '\0';
	if (oldp == NULL) {
		*oldlenp = (size_t)n + 1;
		return (0);
	}
	if (*oldlenp < (size_t)n + 1) {
		errno = ENOMEM;
		return (-1);
	}
	memcpy(oldp, buf, (size_t)n + 1);
	*oldlenp = (size_t)n + 1;
	return (0);
}

#endif /* __linux__ */

#ifdef __APPLE__

#define	kinfo_proc	darwin_kinfo_proc
#include <sys/sysctl.h>
#undef	kinfo_proc

/*
 * darwin_state: the state of a process macOS gives as SRUN, from its
 * threads, as macOS's ps(1) finds it: running if a thread runs, stopped
 * if all are, else
 * sleeping, uninterruptibly if a thread is (FreeBSD's D).  macOS's
 * p_stat is SRUN for a sleeping process.  The threads of a process the
 * caller may not inspect cannot be read; it is taken to be sleeping,
 * as macOS's ps(1) shows it.
 */
static void
darwin_state(struct kinfo_proc *kp)
{
	struct proc_threadinfo pth;
	uint64_t tids[256];
	int i, n, running, stopped, uninter, slp;

	/* macOS's p_stat tells a stopped process and a zombie. */
	if (kp->ki_stat != SRUN)
		return;
	n = proc_pidinfo(kp->ki_pid, PROC_PIDLISTTHREADS, 0, tids,
	    sizeof(tids));
	running = stopped = uninter = 0;
	slp = -1;
	for (i = 0; n > 0 && i < n / (int)sizeof(tids[0]); i++) {
		if (proc_pidinfo(kp->ki_pid, PROC_PIDTHREADINFO, tids[i], &pth,
		    sizeof(pth)) != (int)sizeof(pth))
			continue;
		switch (pth.pth_run_state) {
		case TH_STATE_RUNNING:
			running++;
			break;
		case TH_STATE_STOPPED:
		case TH_STATE_HALTED:
			stopped++;
			break;
		case TH_STATE_UNINTERRUPTIBLE:
			uninter++;
			/* FALLTHROUGH */
		default:
			if (slp == -1 || pth.pth_sleep_time < slp)
				slp = pth.pth_sleep_time;
			break;
		}
	}
	kp->ki_tdflags &= ~TDF_SINTR;
	if (running > 0)
		kp->ki_stat = SRUN;
	else if (stopped > 0 && stopped == n / (int)sizeof(tids[0]))
		kp->ki_stat = SSTOP;
	else {
		kp->ki_stat = SSLEEP;
		if (uninter == 0)
			kp->ki_tdflags |= TDF_SINTR;
		if (slp > 0)
			kp->ki_slptime = (u_int)slp;
	}
}

static void
fill_darwin(const struct darwin_kinfo_proc *dp, struct kinfo_proc *kp)
{
	struct proc_taskinfo ti;
	struct timeval now;
	int i, ng;
	double age;

	memset(kp, 0, sizeof(*kp));
	kp->ki_structsize = sizeof(*kp);
	kp->ki_pid = dp->kp_proc.p_pid;
	kp->ki_tid = kp->ki_pid;
	kp->ki_ppid = dp->kp_eproc.e_ppid;
	kp->ki_pgid = dp->kp_eproc.e_pgid;
	/* As FreeBSD: 0 without a controlling terminal. */
	kp->ki_tpgid = dp->kp_eproc.e_tdev == -1 ? 0 :
	    (dp->kp_eproc.e_tpgid == -1 ? 100000 : dp->kp_eproc.e_tpgid);
	kp->ki_sid = getsid(kp->ki_pid);
	if (kp->ki_sid == -1)
		kp->ki_sid = 0;
	kp->ki_uid = dp->kp_eproc.e_ucred.cr_uid;
	kp->ki_ruid = dp->kp_eproc.e_pcred.p_ruid;
	kp->ki_svuid = dp->kp_eproc.e_pcred.p_svuid;
	kp->ki_rgid = dp->kp_eproc.e_pcred.p_rgid;
	kp->ki_svgid = dp->kp_eproc.e_pcred.p_svgid;
	ng = dp->kp_eproc.e_ucred.cr_ngroups;
	if (ng > KI_NGROUPS) {
		ng = KI_NGROUPS;
		kp->ki_cr_flags |= KI_CRF_GRP_OVERFLOW;
	}
	for (i = 0; i < ng; i++)
		kp->ki_groups[i] = dp->kp_eproc.e_ucred.cr_groups[i];
	kp->ki_ngroups = (short)ng;
	kp->ki_flag = (dp->kp_proc.p_flag & (P_CONTROLT | P_PPWAIT |
	    P_SYSTEM | P_TRACED | P_WEXIT | P_SUGID)) | P_INMEM;
	kp->ki_sflag = PS_INMEM;
	kp->ki_stat = dp->kp_proc.p_stat;
	darwin_state(kp);
	kp->ki_nice = dp->kp_proc.p_nice;
	kp->ki_tdev = dp->kp_eproc.e_tdev == -1 ? (uint64_t)NODEV :
	    (uint64_t)dp->kp_eproc.e_tdev;
	kp->ki_tdev_freebsd11 = (uint32_t)kp->ki_tdev;
	if ((kp->ki_flag & P_CONTROLT) != 0 && kp->ki_tdev != (uint64_t)NODEV) {
		kp->ki_kiflag |= KI_CTTY;
		kp->ki_tsid = kp->ki_sid;
	}
	if (kp->ki_sid == kp->ki_pid)
		kp->ki_kiflag |= KI_SLEADER;
	(void)strlcpy(kp->ki_comm, dp->kp_proc.p_comm, sizeof(kp->ki_comm));
	(void)strlcpy(kp->ki_tdname, dp->kp_proc.p_comm, sizeof(kp->ki_tdname));
	/* macOS does not say what a process waits for. */
	if (kp->ki_stat == SSLEEP)
		(void)strlcpy(kp->ki_wmesg, "sleep", sizeof(kp->ki_wmesg));
	(void)strlcpy(kp->ki_login, dp->kp_eproc.e_login, sizeof(kp->ki_login));
	kp->ki_start = dp->kp_proc.p_starttime;
	kp->ki_pri.pri_class = PRI_TIMESHARE;
	kp->ki_pri.pri_level = (u_char)(PRI_MIN_TIMESHARE + 32 +
	    dp->kp_proc.p_nice + 20);
	kp->ki_pri.pri_native = kp->ki_pri.pri_user = kp->ki_pri.pri_level;
	/* macOS does not say on which processor a process ran. */
	kp->ki_oncpu = NOCPU;
	kp->ki_lastcpu = 0;
	(void)strlcpy(kp->ki_emul, "Darwin Mach-O", sizeof(kp->ki_emul));
	(void)strlcpy(kp->ki_loginclass, "default", sizeof(kp->ki_loginclass));
	/* Sizes and times: only for processes the caller may inspect. */
	if (proc_pidinfo(kp->ki_pid, PROC_PIDTASKINFO, 0, &ti, sizeof(ti)) ==
	    (int)sizeof(ti)) {
		uint64_t cpu = ti.pti_total_user + ti.pti_total_system;

		kp->ki_size = (vm_size_t)ti.pti_virtual_size;
		kp->ki_rssize = (intptr_t)(ti.pti_resident_size /
		    (uint64_t)getpagesize());
		kp->ki_numthreads = ti.pti_threadnum;
		kp->ki_runtime = cpu / 1000;
		kp->ki_rusage.ru_utime.tv_sec = (time_t)(ti.pti_total_user /
		    1000000000ULL);
		kp->ki_rusage.ru_utime.tv_usec = (suseconds_t)(ti.pti_total_user %
		    1000000000ULL / 1000);
		kp->ki_rusage.ru_stime.tv_sec = (time_t)(ti.pti_total_system /
		    1000000000ULL);
		kp->ki_rusage.ru_stime.tv_usec =
		    (suseconds_t)(ti.pti_total_system % 1000000000ULL / 1000);
		kp->ki_rusage.ru_minflt = ti.pti_faults - ti.pti_pageins;
		kp->ki_rusage.ru_majflt = ti.pti_pageins;
		kp->ki_rusage.ru_nvcsw = ti.pti_csw;
		(void)gettimeofday(&now, NULL);
		age = (double)now.tv_sec - (double)kp->ki_start.tv_sec;
		setpct(kp, (double)cpu / 1e9, age);
	}
}

struct kinfo_proc *
mkfb_kinfo_procs(int op, int arg, size_t *countp)
{
	struct darwin_kinfo_proc *dp = NULL;
	struct kinfo_proc *kp;
	size_t len, n, i, k;
	int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_ALL, 0 };
	int tries;

	if ((op & ~KERN_PROC_INC_THREAD) == KERN_PROC_PID) {
		mib[2] = KERN_PROC_PID;
		mib[3] = arg;
	}
	for (tries = 0; tries < 8; tries++) {
		len = 0;
		if (sysctl(mib, 4, NULL, &len, NULL, 0) == -1)
			return (NULL);
		len += len / 8 + sizeof(*dp);
		free(dp);
		if ((dp = malloc(len)) == NULL)
			return (NULL);
		if (sysctl(mib, 4, dp, &len, NULL, 0) == 0)
			break;
		if (errno != ENOMEM) {
			free(dp);
			return (NULL);
		}
	}
	n = len / sizeof(*dp);
	if ((kp = calloc(n + 1, sizeof(*kp))) == NULL) {
		free(dp);
		return (NULL);
	}
	for (i = k = 0; i < n; i++) {
		fill_darwin(&dp[i], &kp[k]);
		if (want(&kp[k], op, arg))
			k++;
	}
	free(dp);
	*countp = k;
	return (kp);
}

/*
 * KERN_PROCARGS2: argc, the executable's path, padding, the arguments
 * and then the environment, each NUL-terminated.
 */
char **
mkfb_proc_strings(pid_t pid, int what, int nchr)
{
	int mib[3] = { CTL_KERN, KERN_PROCARGS2, (int)pid };
	char *buf, *p, *end, **v, *s;
	size_t len, total, k, n, need;
	int argc, argmax, i;

	len = sizeof(argmax);
	if (sysctlbyname("kern.argmax", &argmax, &len, NULL, 0) == -1)
		argmax = 1024 * 1024;
	if ((buf = malloc((size_t)argmax)) == NULL)
		return (NULL);
	len = (size_t)argmax;
	if (sysctl(mib, 3, buf, &len, NULL, 0) == -1 || len < sizeof(int)) {
		free(buf);
		return (NULL);
	}
	end = buf + len;
	memcpy(&argc, buf, sizeof(argc));
	p = buf + sizeof(argc);
	/* The executable's path and its padding. */
	while (p < end && *p != '\0')
		p++;
	while (p < end && *p == '\0')
		p++;
	if (what == KERN_PROC_ENV) {
		for (i = 0; i < argc && p < end; i++)
			p += strlen(p) + 1;
		n = 0;
		for (s = p; s < end && *s != '\0'; s += strlen(s) + 1)
			n++;
	} else
		n = (size_t)argc;
	total = 0;
	for (k = 0, s = p; k < n && s < end; k++) {
		need = strlen(s) + 1;
		if (nchr > 0 && total + need > (size_t)nchr)
			break;
		total += need;
		s += need;
	}
	n = k;
	if (n == 0 || (v = malloc((n + 1) * sizeof(*v) + total)) == NULL) {
		free(buf);
		return (NULL);
	}
	s = (char *)(v + n + 1);
	memcpy(s, p, total);
	free(buf);
	for (k = 0; k < n; k++) {
		v[k] = s;
		s += strlen(s) + 1;
	}
	v[n] = NULL;
	return (v);
}

static int
pathname(pid_t pid, void *oldp, size_t *oldlenp)
{
	char buf[PROC_PIDPATHINFO_MAXSIZE];
	int n;

	if ((n = proc_pidpath(pid, buf, sizeof(buf))) <= 0)
		return (-1);
	if (oldp == NULL) {
		*oldlenp = (size_t)n + 1;
		return (0);
	}
	if (*oldlenp < (size_t)n + 1) {
		errno = ENOMEM;
		return (-1);
	}
	memcpy(oldp, buf, (size_t)n + 1);
	*oldlenp = (size_t)n + 1;
	return (0);
}

#endif /* __APPLE__ */

#if defined(__NetBSD__) || defined(__OpenBSD__)

#include "bsd_native.h"

#define	SIGCOPY(set, words)						\
	memcpy(&(set), (words), MIN(sizeof(set), sizeof(words)))

static void
fill_bsd(const struct mkfb_bsd_proc *np, struct kinfo_proc *kp, int fscale)
{
	int i;

	memset(kp, 0, sizeof(*kp));
	kp->ki_structsize = sizeof(*kp);
	kp->ki_pid = np->pid;
	kp->ki_tid = kp->ki_pid;
	kp->ki_ppid = np->ppid;
	kp->ki_pgid = np->pgid;
	kp->ki_sid = np->sid;
	/*
	 * As FreeBSD: 0 without a controlling terminal, and NO_PID for
	 * a terminal without a foreground process group.
	 */
	kp->ki_tpgid = np->tdev == UINT64_MAX ? 0 :
	    np->tpgid == -1 ? 100000 : np->tpgid;
	kp->ki_uid = np->uid;
	kp->ki_ruid = np->ruid;
	kp->ki_svuid = np->svuid;
	kp->ki_rgid = np->rgid;
	kp->ki_svgid = np->svgid;
	/* As FreeBSD: the effective group, then the supplementary ones. */
	kp->ki_groups[0] = np->gid;
	for (i = 0; i < np->ngroups && i + 1 < KI_NGROUPS; i++)
		kp->ki_groups[i + 1] = np->groups[i];
	if (i < np->ngroups)
		kp->ki_cr_flags |= KI_CRF_GRP_OVERFLOW;
	kp->ki_ngroups = (short)(i + 1);
	kp->ki_jobc = (short)np->jobc;
	kp->ki_flag = P_INMEM;
	if (np->flags & MKFB_BSD_CTTY)
		kp->ki_flag |= P_CONTROLT;
	if (np->flags & MKFB_BSD_PPWAIT)
		kp->ki_flag |= P_PPWAIT;
	if (np->flags & MKFB_BSD_SYSTEM)
		kp->ki_flag |= P_SYSTEM | P_KPROC;
	if (np->flags & MKFB_BSD_TRACED)
		kp->ki_flag |= P_TRACED;
	if (np->flags & MKFB_BSD_WEXIT)
		kp->ki_flag |= P_WEXIT;
	if (np->flags & MKFB_BSD_SUGID)
		kp->ki_flag |= P_SUGID;
	kp->ki_sflag = PS_INMEM;
	switch (np->state) {
	case MKFB_BSD_IDL:
		kp->ki_stat = SIDL;
		break;
	case MKFB_BSD_RUN:
		kp->ki_stat = SRUN;
		break;
	case MKFB_BSD_STOP:
		kp->ki_stat = SSTOP;
		break;
	case MKFB_BSD_ZOMB:
		kp->ki_stat = SZOMB;
		break;
	default:
		kp->ki_stat = SSLEEP;
		kp->ki_tdflags |= TDF_SINTR;
		break;
	}
	kp->ki_nice = (signed char)np->nice;
	kp->ki_tdev = np->tdev == UINT64_MAX ? (uint64_t)NODEV : np->tdev;
	kp->ki_tdev_freebsd11 = (uint32_t)kp->ki_tdev;
	if ((kp->ki_flag & P_CONTROLT) != 0 && kp->ki_tdev != (uint64_t)NODEV) {
		kp->ki_kiflag |= KI_CTTY;
		kp->ki_tsid = kp->ki_sid;
	}
	if (kp->ki_sid == kp->ki_pid)
		kp->ki_kiflag |= KI_SLEADER;
	(void)strlcpy(kp->ki_comm, np->comm, sizeof(kp->ki_comm));
	(void)strlcpy(kp->ki_tdname, np->comm, sizeof(kp->ki_tdname));
	if (kp->ki_stat == SSLEEP)
		(void)strlcpy(kp->ki_wmesg, np->wmesg, sizeof(kp->ki_wmesg));
	(void)strlcpy(kp->ki_login, np->login, sizeof(kp->ki_login));
	(void)strlcpy(kp->ki_emul, np->emul, sizeof(kp->ki_emul));
	(void)strlcpy(kp->ki_loginclass, "default", sizeof(kp->ki_loginclass));
	kp->ki_start.tv_sec = (time_t)np->start_sec;
	kp->ki_start.tv_usec = (suseconds_t)np->start_usec;
	kp->ki_pri.pri_class = PRI_TIMESHARE;
	kp->ki_pri.pri_level = (u_char)(PRI_MIN_TIMESHARE + 32 + np->nice +
	    20);
	kp->ki_pri.pri_native = kp->ki_pri.pri_user = kp->ki_pri.pri_level;
	kp->ki_oncpu = kp->ki_stat == SRUN ? np->cpuid : NOCPU;
	kp->ki_lastcpu = np->cpuid;
	kp->ki_numthreads = np->nlwps;
	kp->ki_size = (vm_size_t)np->vsize;
	kp->ki_rssize = (segsz_t)np->rss;
	kp->ki_tsize = (segsz_t)np->tsize;
	kp->ki_dsize = (segsz_t)np->dsize;
	kp->ki_ssize = (segsz_t)np->ssize;
	kp->ki_runtime = (uint64_t)np->rtime_sec * 1000000 +
	    (uint64_t)np->rtime_usec;
	kp->ki_rusage.ru_utime.tv_sec = (time_t)np->utime_sec;
	kp->ki_rusage.ru_utime.tv_usec = (suseconds_t)np->utime_usec;
	kp->ki_rusage.ru_stime.tv_sec = (time_t)np->stime_sec;
	kp->ki_rusage.ru_stime.tv_usec = (suseconds_t)np->stime_usec;
	kp->ki_rusage.ru_maxrss = (long)np->maxrss;
	kp->ki_rusage.ru_minflt = (long)np->minflt;
	kp->ki_rusage.ru_majflt = (long)np->majflt;
	kp->ki_rusage.ru_nswap = (long)np->nswap;
	kp->ki_rusage.ru_inblock = (long)np->inblock;
	kp->ki_rusage.ru_oublock = (long)np->oublock;
	kp->ki_rusage.ru_msgsnd = (long)np->msgsnd;
	kp->ki_rusage.ru_msgrcv = (long)np->msgrcv;
	kp->ki_rusage.ru_nsignals = (long)np->nsignals;
	kp->ki_rusage.ru_nvcsw = (long)np->nvcsw;
	kp->ki_rusage.ru_nivcsw = (long)np->nivcsw;
	kp->ki_pctcpu = (fixpt_t)((uint64_t)np->pctcpu * MKFB_FSCALE /
	    (uint64_t)(fscale > 0 ? fscale : MKFB_FSCALE));
	kp->ki_swtime = np->swtime;
	kp->ki_slptime = np->slptime;
	kp->ki_estcpu = (u_int)np->estcpu;
	/*
	 * The members are the host's sigset_t: four 32-bit words on
	 * NetBSD, as on FreeBSD, and one on OpenBSD.
	 */
	SIGCOPY(kp->ki_siglist, np->siglist);
	SIGCOPY(kp->ki_sigmask, np->sigmask);
	SIGCOPY(kp->ki_sigignore, np->sigignore);
	SIGCOPY(kp->ki_sigcatch, np->sigcatch);
}

struct kinfo_proc *
mkfb_kinfo_procs(int op, int arg, size_t *countp)
{
	struct mkfb_bsd_proc *np;
	struct kinfo_proc *kp;
	size_t n, i, k;
	int fscale;

	if (mkfb_bsd_procs((op & ~KERN_PROC_INC_THREAD) == KERN_PROC_PID ?
	    arg : 0, &np, &n) == -1)
		return (NULL);
	if ((kp = calloc(n + 1, sizeof(*kp))) == NULL) {
		free(np);
		return (NULL);
	}
	fscale = mkfb_bsd_fscale();
	for (i = k = 0; i < n; i++) {
		fill_bsd(&np[i], &kp[k], fscale);
		if (want(&kp[k], op, arg))
			k++;
	}
	free(np);
	*countp = k;
	return (kp);
}

char **
mkfb_proc_strings(pid_t pid, int what, int nchr)
{
	char *buf, *s, **v;
	size_t len, total, k, n, need;

	if ((buf = mkfb_bsd_procargs((int)pid, what == KERN_PROC_ENV,
	    &len)) == NULL)
		return (NULL);
	/* An argument can be empty; the length ends the strings. */
	n = total = 0;
	for (s = buf; s < buf + len; s += need, n++) {
		need = strlen(s) + 1;
		if (nchr > 0 && total + need > (size_t)nchr)
			break;
		total += need;
	}
	if (n == 0 || (v = malloc((n + 1) * sizeof(*v) + total)) == NULL) {
		free(buf);
		return (NULL);
	}
	s = (char *)(v + n + 1);
	memcpy(s, buf, total);
	free(buf);
	for (k = 0; k < n; k++) {
		v[k] = s;
		s += strlen(s) + 1;
	}
	v[n] = NULL;
	return (v);
}

static int
pathname(pid_t pid, void *oldp, size_t *oldlenp)
{
	char buf[PATH_MAX];
	size_t n;

	if (mkfb_bsd_pathname((int)pid, buf, sizeof(buf)) == -1)
		return (-1);
	n = strlen(buf) + 1;
	if (oldp == NULL) {
		*oldlenp = n;
		return (0);
	}
	if (*oldlenp < n) {
		errno = ENOMEM;
		return (-1);
	}
	memcpy(oldp, buf, n);
	*oldlenp = n;
	return (0);
}

#endif /* __NetBSD__ || __OpenBSD__ */

/*
 * The sysctl kern.proc: name is { CTL_KERN, KERN_PROC, op[, arg] }.
 */
int
mkfb_sysctl_kern_proc(const int *name, u_int namelen, void *oldp,
    size_t *oldlenp)
{
	struct kinfo_proc *kp;
	char **v;
	size_t n, len, i, off;
	int op, arg;

	if (namelen < 3) {
		errno = EINVAL;
		return (-1);
	}
	op = name[2];
	arg = namelen > 3 ? name[3] : 0;
	switch (op & ~KERN_PROC_INC_THREAD) {
	case KERN_PROC_ARGS:
	case KERN_PROC_ENV:
		v = mkfb_proc_strings((pid_t)arg, op, 0);
		len = 0;
		for (i = 0; v != NULL && v[i] != NULL; i++)
			len += strlen(v[i]) + 1;
		if (oldp == NULL) {
			*oldlenp = len;
			free(v);
			return (0);
		}
		if (*oldlenp < len) {
			free(v);
			errno = ENOMEM;
			return (-1);
		}
		for (i = 0, off = 0; v != NULL && v[i] != NULL; i++) {
			memcpy((char *)oldp + off, v[i], strlen(v[i]) + 1);
			off += strlen(v[i]) + 1;
		}
		*oldlenp = len;
		free(v);
		return (0);
	case KERN_PROC_PATHNAME:
		return (pathname(arg == -1 ? getpid() : (pid_t)arg, oldp,
		    oldlenp));
	default:
		break;
	}
	if ((kp = mkfb_kinfo_procs(op, arg, &n)) == NULL)
		return (-1);
	if ((op & ~KERN_PROC_INC_THREAD) == KERN_PROC_PID && n == 0) {
		free(kp);
		errno = ESRCH;
		return (-1);
	}
	len = n * sizeof(*kp);
	if (oldp == NULL) {
		/* Room for processes that start before the next call. */
		*oldlenp = len + 16 * sizeof(*kp);
		free(kp);
		return (0);
	}
	if (*oldlenp < len) {
		memcpy(oldp, kp, *oldlenp / sizeof(*kp) * sizeof(*kp));
		*oldlenp = *oldlenp / sizeof(*kp) * sizeof(*kp);
		free(kp);
		errno = ENOMEM;
		return (-1);
	}
	memcpy(oldp, kp, len);
	*oldlenp = len;
	free(kp);
	return (0);
}

static int
answer_int(int v, void *oldp, size_t *oldlenp)
{

	if (oldp == NULL) {
		*oldlenp = sizeof(v);
		return (0);
	}
	if (*oldlenp < sizeof(v)) {
		errno = ENOMEM;
		return (-1);
	}
	memcpy(oldp, &v, sizeof(v));
	*oldlenp = sizeof(v);
	return (0);
}

/*
 * The sysctl names that ps(1) reads with the processes: FreeBSD's
 * scheduler's fixed-point scale and decay (kern.fscale, kern.ccpu),
 * the largest process ID (kern.pid_max) and the number of pages of
 * memory (hw.availpages).  Returns 1 with the answer in *rv for these
 * names, 0 for others.
 */
int	mkfb_sysctl_procname(const char *, void *, size_t *, int *);

int
mkfb_sysctl_procname(const char *name, void *oldp, size_t *oldlenp, int *rv)
{
	long pages;
	int v;

	if (strcmp(name, "kern.fscale") == 0)
		v = MKFB_FSCALE;
	else if (strcmp(name, "kern.ccpu") == 0)
		v = MKFB_CCPU;
	else if (strcmp(name, "kern.pid_max") == 0) {
#ifdef __linux__
		char buf[32];

		v = 4194304;
		if (readfile("/proc/sys/kernel/pid_max", buf, sizeof(buf),
		    NULL) == 0)
			v = atoi(buf);
#else
		v = 99999;
#endif
	} else if (strcmp(name, "hw.availpages") == 0) {
		long av;

		pages = sysconf(_SC_PHYS_PAGES);
		if (oldp == NULL) {
			*oldlenp = sizeof(av);
			*rv = 0;
			return (1);
		}
		if (*oldlenp < sizeof(av)) {
			errno = ENOMEM;
			*rv = -1;
			return (1);
		}
		av = pages;
		memcpy(oldp, &av, sizeof(av));
		*oldlenp = sizeof(av);
		*rv = 0;
		return (1);
	} else
		return (0);
	*rv = answer_int(v, oldp, oldlenp);
	return (1);
}
