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
 * The kernel's processor and memory counters that top(1) reads by
 * sysctl name, from the host: /proc on Linux, the Mach host
 * statistics on macOS.  The values keep FreeBSD's units (pages,
 * clock ticks) and types; where the host has no counterpart the
 * nearest one is used:
 *
 *	vm.stats.vm.v_laundry_count	0 (no laundry queue)
 *	vm.stats.vm.v_wire_count	Linux: memory in no LRU list and
 *					not free (the kernel's own,
 *					slab, page tables)
 *	vfs.bufspace			Linux: Buffers; macOS: 0
 *	kern.lastpid			macOS: the process started last
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/resource.h>
#include <sys/sysctl.h>
#include <sys/time.h>

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#if defined(__NetBSD__) || defined(__OpenBSD__)
#include <sys/user.h>

#include "bsd_native.h"
#endif
#ifdef __APPLE__
#include <mach/mach.h>
#include <mach/mach_host.h>
#include <mach/processor_info.h>
#include <mach/vm_statistics.h>
#include <sys/user.h>
#endif

int	mkfb_sysctl_vmname(const char *, void *, size_t *, int *);
int	mkfb_swapinfo(u_int *, u_int *, int *);

struct vmcounts {
	u_int		active;
	u_int		inactive;
	u_int		wire;
	u_int		free;
	uint64_t	swapin;
	uint64_t	swapout;
	long		bufspace;
};

static int
answer(const void *v, size_t len, void *oldp, size_t *oldlenp)
{

	if (oldp == NULL) {
		*oldlenp = len;
		return (0);
	}
	if (*oldlenp < len) {
		*oldlenp = len;
		errno = ENOMEM;
		return (-1);
	}
	memcpy(oldp, v, len);
	*oldlenp = len;
	return (0);
}

static int
ncpus(void)
{
	long n;

	n = sysconf(_SC_NPROCESSORS_CONF);
	return (n < 1 ? 1 : (int)n);
}

#ifdef __linux__
/* meminfo: the value of a line of /proc/meminfo, in kilobytes, or 0. */
static unsigned long long
meminfo(const char *buf, const char *key)
{
	const char *p;
	size_t len;

	len = strlen(key);
	for (p = buf; p != NULL && *p != '\0'; p = strchr(p, '\n')) {
		if (*p == '\n')
			p++;
		if (strncmp(p, key, len) == 0 && p[len] == ':')
			return (strtoull(p + len + 1, NULL, 10));
	}
	return (0);
}

static char *
slurp(const char *path)
{
	FILE *fp;
	char *buf;
	size_t len, n;

	if ((fp = fopen(path, "re")) == NULL)
		return (NULL);
	len = 0;
	if ((buf = malloc(65536)) == NULL) {
		fclose(fp);
		return (NULL);
	}
	while (len < 65535 && (n = fread(buf + len, 1, 65535 - len, fp)) > 0)
		len += n;
	buf[len] = '\0';
	fclose(fp);
	return (buf);
}

/*
 * cptimes: fill times[] (CPUSTATES longs a CPU, ncpu CPUs) from
 * /proc/stat; cpu < 0 fills the total.
 */
static int
cptimes(long *times, int ncpu, int total)
{
	unsigned long long v[8];
	char *buf, *p;
	int cpu, i;

	if ((buf = slurp("/proc/stat")) == NULL)
		return (-1);
	memset(times, 0, sizeof(long) * CPUSTATES * (total ? 1 : ncpu));
	for (p = buf; p != NULL && *p != '\0'; p = strchr(p, '\n')) {
		if (*p == '\n')
			p++;
		if (strncmp(p, "cpu", 3) != 0)
			continue;
		if (p[3] == ' ') {
			if (!total)
				continue;
			cpu = 0;
		} else {
			if (total)
				continue;
			cpu = atoi(p + 3);
			if (cpu < 0 || cpu >= ncpu)
				continue;
		}
		memset(v, 0, sizeof(v));
		p = strchr(p, ' ');
		for (i = 0; i < 8 && p != NULL; i++)
			v[i] = strtoull(p, &p, 10);
		/* user nice system idle iowait irq softirq steal */
		times[cpu * CPUSTATES + CP_USER] = (long)v[0];
		times[cpu * CPUSTATES + CP_NICE] = (long)v[1];
		times[cpu * CPUSTATES + CP_SYS] = (long)(v[2] + v[7]);
		times[cpu * CPUSTATES + CP_INTR] = (long)(v[5] + v[6]);
		times[cpu * CPUSTATES + CP_IDLE] = (long)(v[3] + v[4]);
	}
	free(buf);
	return (0);
}

static int
vmcounts(struct vmcounts *c)
{
	unsigned long long total, freek, act, inact;
	long kpage;
	char *buf, *p;

	memset(c, 0, sizeof(*c));
	if ((buf = slurp("/proc/meminfo")) == NULL)
		return (-1);
	kpage = getpagesize() / 1024;
	total = meminfo(buf, "MemTotal");
	freek = meminfo(buf, "MemFree");
	act = meminfo(buf, "Active");
	inact = meminfo(buf, "Inactive");
	c->active = (u_int)(act / kpage);
	c->inactive = (u_int)(inact / kpage);
	c->free = (u_int)(freek / kpage);
	c->wire = total > freek + act + inact ?
	    (u_int)((total - freek - act - inact) / kpage) : 0;
	c->bufspace = (long)meminfo(buf, "Buffers") * 1024;
	free(buf);
	if ((buf = slurp("/proc/vmstat")) != NULL) {
		if ((p = strstr(buf, "\npswpin ")) != NULL)
			c->swapin = strtoull(p + 8, NULL, 10);
		if ((p = strstr(buf, "\npswpout ")) != NULL)
			c->swapout = strtoull(p + 9, NULL, 10);
		free(buf);
	}
	return (0);
}

static int
lastpid(void)
{
	char *buf, *p;
	int pid;

	pid = 0;
	if ((buf = slurp("/proc/loadavg")) != NULL) {
		if ((p = strrchr(buf, ' ')) != NULL)
			pid = atoi(p + 1);
		free(buf);
	}
	return (pid);
}

/* vm.loadavg, which macOS has and Linux does not. */
static int
loadavg(struct loadavg *la)
{
	double v[3];
	char *buf;
	int i;

	if ((buf = slurp("/proc/loadavg")) == NULL)
		return (-1);
	if (sscanf(buf, "%lf %lf %lf", &v[0], &v[1], &v[2]) != 3) {
		free(buf);
		errno = EIO;
		return (-1);
	}
	free(buf);
	la->fscale = 2048;
	for (i = 0; i < 3; i++)
		la->ldavg[i] = (uint32_t)(v[i] * la->fscale + 0.5);
	return (0);
}

int
mkfb_swapinfo(u_int *total, u_int *used, int *ndev)
{
	unsigned long long st, sf;
	long kpage;
	char *buf, *p;

	if ((buf = slurp("/proc/meminfo")) == NULL)
		return (-1);
	kpage = getpagesize() / 1024;
	st = meminfo(buf, "SwapTotal");
	sf = meminfo(buf, "SwapFree");
	free(buf);
	*total = (u_int)(st / kpage);
	*used = (u_int)((st - sf) / kpage);
	*ndev = 0;
	if ((buf = slurp("/proc/swaps")) != NULL) {
		for (p = strchr(buf, '\n'); p != NULL && p[1] != '\0';
		    p = strchr(p + 1, '\n'))
			(*ndev)++;
		free(buf);
	}
	return (0);
}
#endif /* __linux__ */

#ifdef __APPLE__
static int
cptimes(long *times, int ncpu, int total)
{
	processor_cpu_load_info_t info;
	mach_msg_type_number_t cnt;
	natural_t n;
	int cpu, idx;

	if (host_processor_info(mach_host_self(), PROCESSOR_CPU_LOAD_INFO,
	    &n, (processor_info_array_t *)&info, &cnt) != KERN_SUCCESS)
		return (-1);
	memset(times, 0, sizeof(long) * CPUSTATES * (total ? 1 : ncpu));
	for (cpu = 0; cpu < (int)n && (total || cpu < ncpu); cpu++) {
		idx = total ? 0 : cpu;
		times[idx * CPUSTATES + CP_USER] +=
		    info[cpu].cpu_ticks[CPU_STATE_USER];
		times[idx * CPUSTATES + CP_NICE] +=
		    info[cpu].cpu_ticks[CPU_STATE_NICE];
		times[idx * CPUSTATES + CP_SYS] +=
		    info[cpu].cpu_ticks[CPU_STATE_SYSTEM];
		times[idx * CPUSTATES + CP_IDLE] +=
		    info[cpu].cpu_ticks[CPU_STATE_IDLE];
	}
	(void)vm_deallocate(mach_task_self(), (vm_address_t)info,
	    cnt * sizeof(integer_t));
	return (0);
}

static int
vmcounts(struct vmcounts *c)
{
	vm_statistics64_data_t vs;
	mach_msg_type_number_t cnt;

	memset(c, 0, sizeof(*c));
	cnt = HOST_VM_INFO64_COUNT;
	if (host_statistics64(mach_host_self(), HOST_VM_INFO64,
	    (host_info64_t)&vs, &cnt) != KERN_SUCCESS)
		return (-1);
	c->active = vs.active_count;
	c->inactive = vs.inactive_count;
	c->wire = vs.wire_count;
	c->free = vs.free_count;
	c->swapin = vs.swapins;
	c->swapout = vs.swapouts;
	return (0);
}

#endif /* __APPLE__ */

#if defined(__APPLE__) || defined(__NetBSD__) || defined(__OpenBSD__)
/*
 * The process started last: macOS's process IDs wrap around, and
 * NetBSD's and OpenBSD's are random.
 */
static int
lastpid(void)
{
	struct kinfo_proc *kp;
	struct timeval t;
	size_t i, n;
	int pid;

	pid = 0;
	timerclear(&t);
	if ((kp = mkfb_kinfo_procs(KERN_PROC_PROC, 0, &n)) == NULL)
		return (0);
	for (i = 0; i < n; i++)
		if (timercmp(&kp[i].ki_start, &t, >=)) {
			t = kp[i].ki_start;
			pid = kp[i].ki_pid;
		}
	free(kp);
	return (pid);
}
#endif

#ifdef __APPLE__
int
mkfb_swapinfo(u_int *total, u_int *used, int *ndev)
{
	struct xsw_usage xsu;
	size_t len;
	int pgsz;

	len = sizeof(xsu);
	if (sysctlbyname("vm.swapusage", &xsu, &len, NULL, 0) == -1)
		return (-1);
	pgsz = getpagesize();
	*total = (u_int)(xsu.xsu_total / pgsz);
	*used = (u_int)(xsu.xsu_used / pgsz);
	*ndev = xsu.xsu_total > 0;
	return (0);
}
#endif /* __APPLE__ */

#if defined(__NetBSD__) || defined(__OpenBSD__)
static int
cptimes(long *times, int ncpu, int total)
{
	return (mkfb_bsd_cptime(times, ncpu, total));
}

static int
vmcounts(struct vmcounts *c)
{
	struct mkfb_bsd_vm v;

	if (mkfb_bsd_vm(&v) == -1)
		return (-1);
	memset(c, 0, sizeof(*c));
	c->active = (u_int)v.active;
	c->inactive = (u_int)v.inactive;
	c->wire = (u_int)v.wired;
	c->free = (u_int)v.free;
	c->swapin = v.pgswapin;
	c->swapout = v.pgswapout;
	return (0);
}

static int
loadavg(struct loadavg *la)
{
	uint32_t ld[3];
	long fscale;

	if (mkfb_bsd_loadavg(ld, &fscale) == -1)
		return (-1);
	la->ldavg[0] = ld[0];
	la->ldavg[1] = ld[1];
	la->ldavg[2] = ld[2];
	la->fscale = fscale;
	return (0);
}

int
mkfb_swapinfo(u_int *total, u_int *used, int *ndev)
{
	uint64_t t, u;

	if (mkfb_bsd_swap(&t, &u, ndev) == -1)
		return (-1);
	*total = (u_int)t;
	*used = (u_int)u;
	return (0);
}
#endif /* __NetBSD__ || __OpenBSD__ */

/*
 * mkfb_sysctl_vmname: answer the names above.  Returns 1 with the
 * result in *rv for one of them, 0 for another name.
 */
int
mkfb_sysctl_vmname(const char *name, void *oldp, size_t *oldlenp, int *rv)
{
	struct vmcounts c;
	long *times;
	u_long ul;
	u_int total, used, ui;
	int i, n, ndev;

	if (strcmp(name, "kern.smp.maxcpus") == 0) {
		i = ncpus();
		*rv = answer(&i, sizeof(i), oldp, oldlenp);
	} else if (strcmp(name, "kern.smp.active") == 0) {
		i = ncpus() > 1;
		*rv = answer(&i, sizeof(i), oldp, oldlenp);
	} else if (strcmp(name, "kern.cp_time") == 0 ||
	    strcmp(name, "kern.cp_times") == 0) {
		n = name[11] == 's' ? ncpus() : 1;
		if ((times = calloc((size_t)n * CPUSTATES, sizeof(long))) ==
		    NULL) {
			*rv = -1;
			return (1);
		}
		if (cptimes(times, n, name[11] != 's') == -1)
			*rv = -1;
		else
			*rv = answer(times, sizeof(long) * CPUSTATES * n, oldp,
			    oldlenp);
		free(times);
	} else if (strcmp(name, "kern.lastpid") == 0) {
		i = lastpid();
		*rv = answer(&i, sizeof(i), oldp, oldlenp);
	} else if (strncmp(name, "vm.stats.vm.v_", 14) == 0 ||
	    strcmp(name, "vfs.bufspace") == 0) {
		if (vmcounts(&c) == -1) {
			*rv = -1;
			return (1);
		}
		name += name[0] == 'v' && name[1] == 'f' ? 0 : 14;
		if (strcmp(name, "vfs.bufspace") == 0)
			*rv = answer(&c.bufspace, sizeof(c.bufspace), oldp,
			    oldlenp);
		else if (strcmp(name, "swappgsin") == 0)
			*rv = answer(&c.swapin, sizeof(c.swapin), oldp,
			    oldlenp);
		else if (strcmp(name, "swappgsout") == 0)
			*rv = answer(&c.swapout, sizeof(c.swapout), oldp,
			    oldlenp);
		else {
			if (strcmp(name, "active_count") == 0)
				ui = c.active;
			else if (strcmp(name, "inactive_count") == 0)
				ui = c.inactive;
			else if (strcmp(name, "laundry_count") == 0)
				ui = 0;
			else if (strcmp(name, "wire_count") == 0)
				ui = c.wire;
			else if (strcmp(name, "free_count") == 0)
				ui = c.free;
			else if (strcmp(name, "page_count") == 0)
				ui = (u_int)sysconf(_SC_PHYS_PAGES);
			else
				return (0);
			*rv = answer(&ui, sizeof(ui), oldp, oldlenp);
		}
#if defined(__linux__) || defined(__NetBSD__) || defined(__OpenBSD__)
	} else if (strcmp(name, "vm.loadavg") == 0) {
		struct loadavg la;

		*rv = loadavg(&la) == -1 ? -1 :
		    answer(&la, sizeof(la), oldp, oldlenp);
#endif
	} else if (strcmp(name, "vm.nswapdev") == 0 ||
	    strcmp(name, "vm.swap_maxpages") == 0) {
		if (mkfb_swapinfo(&total, &used, &ndev) == -1) {
			*rv = -1;
			return (1);
		}
		if (name[3] == 'n')
			*rv = answer(&ndev, sizeof(ndev), oldp, oldlenp);
		else {
			ul = total;
			*rv = answer(&ul, sizeof(ul), oldp, oldlenp);
		}
	} else
		return (0);
	return (1);
}
