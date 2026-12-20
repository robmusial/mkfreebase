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
 * FreeBSD's uuidgen(2), which the hosts lack: version 1 UUIDs, from
 * the time in 100-nanosecond intervals since 15 October 1582, a clock
 * sequence and a node.  FreeBSD's kernel takes the node from the
 * address of a network interface, or makes a random one with the
 * multicast bit set when it has none; here it is always random, as
 * RFC 4122 allows, and chosen once per process, with the clock
 * sequence.  A batch gets consecutive times, as on FreeBSD.
 */
#include <sys/types.h>
#include <sys/uuid.h>

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* 100-nanosecond intervals from 1582-10-15 to 1970-01-01. */
#define	UUID_EPOCH	0x01B21DD213814000ULL

int
uuidgen(struct uuid *store, int count)
{
	static uint8_t node[_UUID_NODE_LEN];
	static uint16_t seq;
	static uint64_t last;
	static int init;
	struct timespec ts;
	uint64_t t;
	int i;

	if (count < 1 || count > 2048) {
		errno = EINVAL;
		return (-1);
	}
	if (!init) {
		arc4random_buf(node, sizeof(node));
		node[0] |= 0x01;
		seq = (uint16_t)arc4random_uniform(0x4000);
		init = 1;
	}
	if (clock_gettime(CLOCK_REALTIME, &ts) == -1)
		return (-1);
	t = (uint64_t)ts.tv_sec * 10000000 + (uint64_t)ts.tv_nsec / 100 +
	    UUID_EPOCH;
	/* The time must not go back, nor repeat. */
	if (t <= last)
		t = last + 1;
	for (i = 0; i < count; i++, t++) {
		store[i].time_low = (uint32_t)t;
		store[i].time_mid = (uint16_t)(t >> 32);
		store[i].time_hi_and_version =
		    (uint16_t)(((t >> 48) & 0x0fff) | (1 << 12));
		store[i].clock_seq_hi_and_reserved =
		    (uint8_t)(((seq >> 8) & 0x3f) | 0x80);
		store[i].clock_seq_low = (uint8_t)seq;
		memcpy(store[i].node, node, sizeof(node));
	}
	last = t - 1;
	return (0);
}
