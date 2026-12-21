# The nettools group

Built 2026-12-20 on the Fedora workstation and the MacBook. The group
is `groups/nettools`: FreeBSD's network clients, tcp_wrappers'
table checkers, and the servers that work without FreeBSD's kernel
(inetd, fingerd, tftpd and the line printer system, added
2026-12-20).

## Contents

fetch with libfetch, ftp (tnftp), tftp, nc, finger, whois,
getaddrinfo, tcp_wrappers' tcpd, tcpdchk and tcpdmatch with libwrap,
the TFTP server tftpd, inetd, fingerd with libblocklist, and the line
printer system (`usr.sbin/lpr`: lpd, lpr, lpq, lprm, lpc,
chkprintcap, pac, lptest, lp and the filters lpf, koi2alt and
koi2855). fetch and libfetch link the host's OpenSSL.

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
  now declares it.
- **inetd** (2026-12-20): kqueue(2) with `EVFILT_SIGNAL` and
  `EVFILT_TIMER` on Linux, and pidfile(3), from libmkfb; RPC
  registration through libmkfb's getnetconfigent(3), rpcb_set(3) and
  rpcb_unset(3) (`compat/rpcb.c`), which talk to the host's rpcbind
  through its local socket or UDP, as FreeBSD's do; `struct xucred`
  and `MSG_EOF` (0) on Linux, for the ident and other built-in
  services; built without IPsec, as nc. Recorded patches: its
  configuration and pid file below the install root, and the address
  length from the address family where `sa_len` and its kin are
  missing. Run without root, inetd cannot take on a service's user
  (setusercontext(3) fails), as on FreeBSD.
- **fingerd:** realhostname_sa(3) from libmkfb (`compat/realhostname.c`,
  with FreeBSD's trimdomain(3)), and FreeBSD's libblocklist, built
  with its own portability header; finger below the install root (a
  recorded patch).
- **lpr:** `__ivaliduser_sa()` from libmkfb (`compat/ivaliduser.c`),
  `FD_COPY` and, on Linux, `OXTABS` (Linux's `TAB3`). Recorded
  patches: the spool, lock, socket, printcap, hosts.lpd, pr and
  chkprintcap below the install root, in `common_source/pathnames.h`,
  which the other lpr directories read from its object directory
  (`mk/mkfb.post.mk`); lpd's address lengths. On macOS, printjob.c's
  static function sendfile is renamed after `<sys/socket.h>` has
  declared the host's sendfile(2)
  (`compat/override/compat/lpd_sendfile.h`), and ctlinfo.c is
  compiled without `_FORTIFY_SOURCE`, which makes strlcpy(3) a
  macro.
- **Left out:** bootpd and bootpgw, which add ARP entries through
  FreeBSD's routing socket (`PF_ROUTE`), which Linux lacks.

## Test results

FreeBSD's tests (2026-12-20): tftp's 20 cases run a server and are
skipped without root, on both hosts. tftpd's own tests are not
built (`tests/NOTBUILT`): their test program fills in `sa_len`,
which Linux lacks, and uses pidfile(3), and their cases start tftpd
as root only. inetd, fingerd and the lpr programs have no FreeBSD
tests.

The project's own cases: 9, recorded on FreeBSD 15.2, for the
programs without FreeBSD tests; they check options, usage messages
and errors, not the network. They pass on both hosts.

## Results on 2026-12-21

Built from the repository (`main`, the state prepared for revision
4) on both hosts, with every group installed below one root.

| Host | Cases | Passed | Failed | Skipped | Expected failures | Broken | Recorded cases passed |
|---|---|---|---|---|---|---|---|
| Fedora | 20 | 0 | 0 | 20 | 0 | 0 | 9 of 9 |
| macOS | 20 | 0 | 0 | 20 | 0 | 0 | 9 of 9 |
