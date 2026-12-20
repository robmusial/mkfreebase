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
 * mkfreebase: getaddrinfo(1) names address families and socket types
 * with a table that its Makefile writes from FreeBSD's <sys/socket.h>
 * (usr.bin/getaddrinfo/tables.awk), indexed by the host's values.  The
 * families FreeBSD has and the host does not get values above any
 * real one, FreeBSD's plus 1000, so that the table compiles; the host
 * never returns them.  Included before getaddrinfo's sources by
 * mk/mkfb.post.mk.
 */
#include <sys/socket.h>

#ifndef SOCK_STREAM
#define	SOCK_STREAM	1001
#endif
#ifndef SOCK_DGRAM
#define	SOCK_DGRAM	1002
#endif
#ifndef SOCK_RAW
#define	SOCK_RAW	1003
#endif
#ifndef SOCK_RDM
#define	SOCK_RDM	1004
#endif
#ifndef SOCK_SEQPACKET
#define	SOCK_SEQPACKET	1005
#endif
#ifndef AF_UNSPEC
#define	AF_UNSPEC	1000
#endif
#ifndef AF_UNIX
#define	AF_UNIX	1001
#endif
#ifndef AF_INET
#define	AF_INET	1002
#endif
#ifndef AF_IMPLINK
#define	AF_IMPLINK	1003
#endif
#ifndef AF_PUP
#define	AF_PUP	1004
#endif
#ifndef AF_CHAOS
#define	AF_CHAOS	1005
#endif
#ifndef AF_NETBIOS
#define	AF_NETBIOS	1006
#endif
#ifndef AF_ISO
#define	AF_ISO	1007
#endif
#ifndef AF_ECMA
#define	AF_ECMA	1008
#endif
#ifndef AF_DATAKIT
#define	AF_DATAKIT	1009
#endif
#ifndef AF_CCITT
#define	AF_CCITT	1010
#endif
#ifndef AF_SNA
#define	AF_SNA	1011
#endif
#ifndef AF_DLI
#define	AF_DLI	1013
#endif
#ifndef AF_LAT
#define	AF_LAT	1014
#endif
#ifndef AF_HYLINK
#define	AF_HYLINK	1015
#endif
#ifndef AF_APPLETALK
#define	AF_APPLETALK	1016
#endif
#ifndef AF_ROUTE
#define	AF_ROUTE	1017
#endif
#ifndef AF_LINK
#define	AF_LINK	1018
#endif
#ifndef AF_COIP
#define	AF_COIP	1020
#endif
#ifndef AF_CNT
#define	AF_CNT	1021
#endif
#ifndef AF_IPX
#define	AF_IPX	1023
#endif
#ifndef AF_SIP
#define	AF_SIP	1024
#endif
#ifndef AF_ISDN
#define	AF_ISDN	1026
#endif
#ifndef AF_INET6
#define	AF_INET6	1028
#endif
#ifndef AF_NATM
#define	AF_NATM	1029
#endif
#ifndef AF_ATM
#define	AF_ATM	1030
#endif
#ifndef AF_NETGRAPH
#define	AF_NETGRAPH	1032
#endif
#ifndef AF_SLOW
#define	AF_SLOW	1033
#endif
#ifndef AF_SCLUSTER
#define	AF_SCLUSTER	1034
#endif
#ifndef AF_ARP
#define	AF_ARP	1035
#endif
#ifndef AF_BLUETOOTH
#define	AF_BLUETOOTH	1036
#endif
#ifndef AF_IEEE80211
#define	AF_IEEE80211	1037
#endif
#ifndef AF_NETLINK
#define	AF_NETLINK	1038
#endif
#ifndef AF_INET_SDP
#define	AF_INET_SDP	1040
#endif
#ifndef AF_INET6_SDP
#define	AF_INET6_SDP	1042
#endif
#ifndef AF_HYPERV
#define	AF_HYPERV	1043
#endif
#ifndef AF_DIVERT
#define	AF_DIVERT	1044
#endif
#ifndef AF_IPFWLOG
#define	AF_IPFWLOG	1046
#endif
#ifndef AF_VENDOR00
#define	AF_VENDOR00	1039
#endif
#ifndef AF_VENDOR01
#define	AF_VENDOR01	1041
#endif
#ifndef AF_VENDOR03
#define	AF_VENDOR03	1045
#endif
#ifndef AF_VENDOR04
#define	AF_VENDOR04	1047
#endif
#ifndef AF_VENDOR05
#define	AF_VENDOR05	1049
#endif
#ifndef AF_VENDOR06
#define	AF_VENDOR06	1051
#endif
#ifndef AF_VENDOR07
#define	AF_VENDOR07	1053
#endif
#ifndef AF_VENDOR08
#define	AF_VENDOR08	1055
#endif
#ifndef AF_VENDOR09
#define	AF_VENDOR09	1057
#endif
#ifndef AF_VENDOR10
#define	AF_VENDOR10	1059
#endif
#ifndef AF_VENDOR11
#define	AF_VENDOR11	1061
#endif
#ifndef AF_VENDOR12
#define	AF_VENDOR12	1063
#endif
#ifndef AF_VENDOR13
#define	AF_VENDOR13	1065
#endif
#ifndef AF_VENDOR14
#define	AF_VENDOR14	1067
#endif
#ifndef AF_VENDOR15
#define	AF_VENDOR15	1069
#endif
#ifndef AF_VENDOR16
#define	AF_VENDOR16	1071
#endif
#ifndef AF_VENDOR17
#define	AF_VENDOR17	1073
#endif
#ifndef AF_VENDOR18
#define	AF_VENDOR18	1075
#endif
#ifndef AF_VENDOR19
#define	AF_VENDOR19	1077
#endif
#ifndef AF_VENDOR20
#define	AF_VENDOR20	1079
#endif
#ifndef AF_VENDOR21
#define	AF_VENDOR21	1081
#endif
#ifndef AF_VENDOR22
#define	AF_VENDOR22	1083
#endif
#ifndef AF_VENDOR23
#define	AF_VENDOR23	1085
#endif
#ifndef AF_VENDOR24
#define	AF_VENDOR24	1087
#endif
#ifndef AF_VENDOR25
#define	AF_VENDOR25	1089
#endif
#ifndef AF_VENDOR26
#define	AF_VENDOR26	1091
#endif
#ifndef AF_VENDOR27
#define	AF_VENDOR27	1093
#endif
#ifndef AF_VENDOR28
#define	AF_VENDOR28	1095
#endif
#ifndef AF_VENDOR29
#define	AF_VENDOR29	1097
#endif
#ifndef AF_VENDOR30
#define	AF_VENDOR30	1099
#endif
#ifndef AF_VENDOR31
#define	AF_VENDOR31	1101
#endif
#ifndef AF_VENDOR32
#define	AF_VENDOR32	1103
#endif
#ifndef AF_VENDOR33
#define	AF_VENDOR33	1105
#endif
#ifndef AF_VENDOR34
#define	AF_VENDOR34	1107
#endif
#ifndef AF_VENDOR35
#define	AF_VENDOR35	1109
#endif
#ifndef AF_VENDOR36
#define	AF_VENDOR36	1111
#endif
#ifndef AF_VENDOR37
#define	AF_VENDOR37	1113
#endif
#ifndef AF_VENDOR38
#define	AF_VENDOR38	1115
#endif
#ifndef AF_VENDOR39
#define	AF_VENDOR39	1117
#endif
#ifndef AF_VENDOR40
#define	AF_VENDOR40	1119
#endif
#ifndef AF_VENDOR41
#define	AF_VENDOR41	1121
#endif
#ifndef AF_VENDOR42
#define	AF_VENDOR42	1123
#endif
#ifndef AF_VENDOR43
#define	AF_VENDOR43	1125
#endif
#ifndef AF_VENDOR44
#define	AF_VENDOR44	1127
#endif
#ifndef AF_VENDOR45
#define	AF_VENDOR45	1129
#endif
#ifndef AF_VENDOR46
#define	AF_VENDOR46	1131
#endif
#ifndef AF_VENDOR47
#define	AF_VENDOR47	1133
#endif
