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
- **macOS** (first built there 2026-12-20): FreeBSD's
  `SOCK_NONBLOCK` and `SOCK_CLOEXEC` for socket(2), which macOS
  lacks (whois; `compat/darwin_socket.c`); closefrom(2) (ftp;
  `compat/closefrom.c`); ioctl(2) declared by `<sys/ioccom.h>`, as
  FreeBSD's does (fetch); nc's DSCP names and its `IP_BINDANY` and
  `TCP_MD5SIG`, whose setsockopt(2) calls fail there; tnftp's
  struct option renamed as on Linux; OpenSSL linked with libfetch
  only where the host has it. tcpdchk and tcpdmatch print libwrap's
  messages with a syslog(3) of their own, which on macOS needs the
  symbol name `syslog$DARWIN_EXTSN` that libwrap calls
  (`compat/override/compat/fakelog_syslog.h`).
- **tcpd** names the same tables, and runs a daemon given without a
  directory from FreeBSD's `/usr/libexec` below the install root.
- **tftpd** shares tftp's address-length patches (recorded copies
  for `libexec/tftpd`, and one for `tftpd.c`); glibc declares its
  setgroups(2) in `<grp.h>`, FreeBSD in `<unistd.h>`, where libmkfb
  now declares it. FreeBSD's inetd, which starts tftpd on FreeBSD,
  is left out: it needs kqueue(2) and FreeBSD's RPC library.

## Test results

FreeBSD's tests (2026-12-20): tftp's 20 cases run a server and are
skipped without root, on both hosts. tftpd's own tests are not
built (`tests/NOTBUILT`): their test program fills in `sa_len`,
which Linux lacks, and uses pidfile(3), and their cases start tftpd
as root only.

The project's own cases: 7, recorded on FreeBSD 15.2, for the
programs without FreeBSD tests; they check options, usage messages
and errors, not the network. They pass on both hosts.
