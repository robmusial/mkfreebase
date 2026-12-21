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
 * FreeBSD's signal names (lib/libc/gen/siglist.c: upper case, without
 * "SIG"), for the host's signal numbers, and sig2str(3) and str2sig(3)
 * as FreeBSD's lib/libc/gen/sig2str.c describes them.
 */
#include <ctype.h>
#include <limits.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include <mkfb_config.h>

#define	NAME(sig, name)	[sig] = name

static const char *const signames[] = {
	NAME(0, "Signal 0"),
	NAME(SIGHUP, "HUP"),
	NAME(SIGINT, "INT"),
	NAME(SIGQUIT, "QUIT"),
	NAME(SIGILL, "ILL"),
	NAME(SIGTRAP, "TRAP"),
	NAME(SIGABRT, "ABRT"),
#if defined(SIGEMT)
	NAME(SIGEMT, "EMT"),
#endif
	NAME(SIGFPE, "FPE"),
	NAME(SIGKILL, "KILL"),
	NAME(SIGBUS, "BUS"),
	NAME(SIGSEGV, "SEGV"),
	NAME(SIGSYS, "SYS"),
	NAME(SIGPIPE, "PIPE"),
	NAME(SIGALRM, "ALRM"),
	NAME(SIGTERM, "TERM"),
	NAME(SIGURG, "URG"),
	NAME(SIGSTOP, "STOP"),
	NAME(SIGTSTP, "TSTP"),
	NAME(SIGCONT, "CONT"),
	NAME(SIGCHLD, "CHLD"),
	NAME(SIGTTIN, "TTIN"),
	NAME(SIGTTOU, "TTOU"),
#if defined(SIGIO)
	NAME(SIGIO, "IO"),
#endif
	NAME(SIGXCPU, "XCPU"),
	NAME(SIGXFSZ, "XFSZ"),
	NAME(SIGVTALRM, "VTALRM"),
	NAME(SIGPROF, "PROF"),
	NAME(SIGWINCH, "WINCH"),
#if defined(SIGINFO) && (!defined(SIGPWR) || SIGINFO != SIGPWR)
	NAME(SIGINFO, "INFO"),
#endif
	NAME(SIGUSR1, "USR1"),
	NAME(SIGUSR2, "USR2"),
#if defined(SIGSTKFLT)
	NAME(SIGSTKFLT, "STKFLT"),
#endif
#if defined(SIGPWR)
	NAME(SIGPWR, "PWR"),
#endif
};

const int mkfb_sys_nsig = sizeof(signames) / sizeof(signames[0]);

/*
 * FreeBSD's sys_signame has NSIG entries, and programs read that many
 * (killall(1) lists them).  Linux's NSIG (65) covers its real-time
 * signals, which FreeBSD's table has no names for; they get the names
 * sig2str() gives them ("RTMIN+1"), when the program starts, since
 * the GNU C library's SIGRTMIN is known only then.
 */
const char *mkfb_sys_signame[NSIG];
static char rtnames[NSIG][SIG2STR_MAX];

static void __attribute__((constructor))
mkfb_signame_init(void)
{
	int sig;

	for (sig = 0; sig < NSIG; sig++) {
		if (sig < mkfb_sys_nsig && signames[sig] != NULL)
			mkfb_sys_signame[sig] = signames[sig];
		else {
			if (sig == 0 || sig2str(sig, rtnames[sig]) != 0)
				(void)snprintf(rtnames[sig], SIG2STR_MAX,
				    "%d", sig);
			mkfb_sys_signame[sig] = rtnames[sig];
		}
	}
}

/*
 * FreeBSD's descriptions of the signals (sys_siglist in the same
 * file), for the host's signal numbers.  glibc has other words for
 * some ("Stopped" for SIGTSTP, "CPU time limit exceeded"), and Apple's
 * strsignal(3) adds the number ("Terminated: 15").  A signal FreeBSD
 * lacks keeps the host's description.
 */
static const char *const siglist[] = {
	NAME(SIGHUP, "Hangup"),
	NAME(SIGINT, "Interrupt"),
	NAME(SIGQUIT, "Quit"),
	NAME(SIGILL, "Illegal instruction"),
	NAME(SIGTRAP, "Trace/BPT trap"),
	NAME(SIGABRT, "Abort trap"),
#if defined(SIGEMT)
	NAME(SIGEMT, "EMT trap"),
#endif
	NAME(SIGFPE, "Floating point exception"),
	NAME(SIGKILL, "Killed"),
	NAME(SIGBUS, "Bus error"),
	NAME(SIGSEGV, "Segmentation fault"),
	NAME(SIGSYS, "Bad system call"),
	NAME(SIGPIPE, "Broken pipe"),
	NAME(SIGALRM, "Alarm clock"),
	NAME(SIGTERM, "Terminated"),
	NAME(SIGURG, "Urgent I/O condition"),
	NAME(SIGSTOP, "Suspended (signal)"),
	NAME(SIGTSTP, "Suspended"),
	NAME(SIGCONT, "Continued"),
	NAME(SIGCHLD, "Child exited"),
	NAME(SIGTTIN, "Stopped (tty input)"),
	NAME(SIGTTOU, "Stopped (tty output)"),
#if defined(SIGIO)
	NAME(SIGIO, "I/O possible"),
#endif
	NAME(SIGXCPU, "Cputime limit exceeded"),
	NAME(SIGXFSZ, "Filesize limit exceeded"),
	NAME(SIGVTALRM, "Virtual timer expired"),
	NAME(SIGPROF, "Profiling timer expired"),
	NAME(SIGWINCH, "Window size changes"),
#if defined(SIGINFO) && (!defined(SIGPWR) || SIGINFO != SIGPWR)
	NAME(SIGINFO, "Information request"),
#endif
	NAME(SIGUSR1, "User defined signal 1"),
	NAME(SIGUSR2, "User defined signal 2"),
};

#undef strsignal

char *
mkfb_strsignal(int sig)
{
	if (sig > 0 && (size_t)sig < sizeof(siglist) / sizeof(siglist[0]) &&
	    siglist[sig] != NULL)
		return ((char *)(uintptr_t)siglist[sig]);
	return (strsignal(sig));
}

#ifndef MKFB_HAVE_SIG2STR

#ifdef SIGRTMIN
static const char rtmin_str[] = "RTMIN";
static const char rtmax_str[] = "RTMAX";
#endif

int
sig2str(int signum, char *str)
{
#ifdef SIGRTMAX
	if (signum <= 0 || signum > SIGRTMAX)
		return (-1);
#else
	if (signum <= 0 || signum >= mkfb_sys_nsig)
		return (-1);
#endif
	if (signum < mkfb_sys_nsig && signames[signum] != NULL)
		(void)strlcpy(str, signames[signum], SIG2STR_MAX);
#ifdef SIGRTMIN
	else if (signum < SIGRTMIN)
		(void)snprintf(str, SIG2STR_MAX, "%d", signum);
	else if (signum == SIGRTMIN)
		(void)strlcpy(str, rtmin_str, SIG2STR_MAX);
	else if (signum == SIGRTMAX)
		(void)strlcpy(str, rtmax_str, SIG2STR_MAX);
	else if (signum <= (SIGRTMIN + SIGRTMAX) / 2)
		(void)snprintf(str, SIG2STR_MAX, "%s+%d", rtmin_str,
		    signum - SIGRTMIN);
	else
		(void)snprintf(str, SIG2STR_MAX, "%s-%d", rtmax_str,
		    SIGRTMAX - signum);
#else
	else
		(void)snprintf(str, SIG2STR_MAX, "%d", signum);
#endif
	return (0);
}

int
str2sig(const char * __restrict str, int * __restrict pnum)
{
	const char *errstr;
	long long n;
	int sig;
#ifdef SIGRTMIN
	int rtend = sizeof(rtmin_str) - 1;
#endif

	if (strncasecmp(str, "SIG", 3) == 0)
		str += 3;
#ifdef SIGRTMIN
	if (strncasecmp(str, rtmin_str, sizeof(rtmin_str) - 1) == 0 ||
	    strncasecmp(str, rtmax_str, sizeof(rtmax_str) - 1) == 0) {
		sig = (toupper((unsigned char)str[4]) == 'X') ? SIGRTMAX :
		    SIGRTMIN;
		n = 0;
		if (str[rtend] == '+' || str[rtend] == '-') {
			n = strtonum(str + rtend, INT_MIN, INT_MAX, &errstr);
			if (n == 0 || errstr != NULL)
				return (-1);
		} else if (str[rtend] != '\0')
			return (-1);
		sig += (int)n;
		if (sig < SIGRTMIN || sig > SIGRTMAX)
			return (-1);
		*pnum = sig;
		return (0);
	}
#endif
	if (isdigit((unsigned char)str[0])) {
#ifdef SIGRTMAX
		n = strtonum(str, 1, SIGRTMAX, &errstr);
#else
		n = strtonum(str, 1, mkfb_sys_nsig - 1, &errstr);
#endif
		if (errstr == NULL) {
			*pnum = (int)n;
			return (0);
		}
	}
	for (sig = 1; sig < mkfb_sys_nsig; sig++) {
		if (signames[sig] != NULL &&
		    strcasecmp(signames[sig], str) == 0) {
			*pnum = sig;
			return (0);
		}
	}
#if defined(SIGINFO) && defined(SIGPWR) && SIGINFO == SIGPWR
	/* FreeBSD's name for the signal that stands in for SIGINFO. */
	if (strcasecmp(str, "INFO") == 0) {
		*pnum = SIGINFO;
		return (0);
	}
#endif
	return (-1);
}

#endif /* !MKFB_HAVE_SIG2STR */

#undef signal

void
(*mkfb_signal(int sig, void (*handler)(int)))(int)
{

	if ((sig == SIGKILL || sig == SIGSTOP) && handler == SIG_DFL)
		return (SIG_DFL);
	return (signal(sig, handler));
}
