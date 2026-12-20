# The nettools group

Built 2026-12-20 on the Fedora workstation and the MacBook. The group
is `groups/nettools`: FreeBSD's network clients and tcp_wrappers'
table checkers.

## Contents

fetch with libfetch, ftp (tnftp), tftp, nc, finger, whois,
getaddrinfo, tcp_wrappers' tcpd, tcpdchk and tcpdmatch with libwrap,
and the TFTP server tftpd. fetch and libfetch link the host's
OpenSSL.

## What the group needed

- **nc** is built without IPsec (`-e`, `-E`): FreeBSD's libipsec
  sets policies through the kernel's PF_KEY interface. The TCP and
  socket options Linux lacks or names differently are mapped or
  given values that fail (`compat/override/compat/nc_tcp.h`).
  FreeBSD's statistics library is not built (`WITHOUT_STATS`).
- **libfetch:** `INFTIM`, `EAUTH` and `ENEEDAUTH`, `SO_NOSIGPIPE`,
  `IPPORT_MAX`, `IP_PORTRANGE`, the socket address lengths
  (`sin_len`, `ss_len`; a recorded patch for ftp.c), `fpos_t` and
  `TCP_NOPUSH`.
- **tftp** passes the peer's address length from `ss_len`, which
  Linux lacks (recorded patches). Most of its sources are tftpd's,
  in `libexec/tftpd`, reached through `.PATH`: `build.sh` now applies
  a directory's patch to such a file, and NOTICES names the original.
- **fetch:** setproctitle(3), `TCSASOFT`, `once_flag` and strnstr(3).
- **finger:** getutxuser(3).
- **getaddrinfo** prints FreeBSD's address family names and
  numbers; gai_strerror(3) gives FreeBSD's messages
  (`compat/gai_strerror.c`).
- **ftp (tnftp):** `<sys/syslimits.h>`, `struct option`, the address
  length, sysctlbyname(3).
- **tcp_wrappers:** `tcpd.h` declares `FILE` unless FreeBSD's
  `<stdio.h>` has; its `struct option` meets getopt_long's
  (`compat/override/compat/wrap_option.h`); netgroup matching calls
  yp_get_default_domain(3), and the NIS domain name is FreeBSD's
  empty string where Linux says "(none)" (`compat/ypdomain.c`).
  `hosts.allow` and `hosts.deny` are below the install root.
- **tcpd** names the same tables, and runs a daemon given without a
  directory from FreeBSD's `/usr/libexec` below the install root.
- **tftpd** shares tftp's address-length patches (recorded copies
  for `libexec/tftpd`, and one for `tftpd.c`); glibc declares its
  setgroups(2) in `<grp.h>`, FreeBSD in `<unistd.h>`, where libmkfb
  now declares it. FreeBSD's inetd, which starts tftpd on FreeBSD,
  is left out: it needs kqueue(2) and FreeBSD's RPC library.

## Test results

See the end of this file for the numbers of the latest run.
