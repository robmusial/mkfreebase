# The commutils group

Built 2026-12-20 on the Fedora workstation and the MacBook. The group
is `groups/commutils`: FreeBSD's tools for mail, serial lines,
messages to other users and logins.

## Contents

mail (Mail, mailx), from, msgs, write, wall, talk, last, lastlogin,
logins, tip and cu, chat and ssh-copy-id; and two daemons: talkd
(ntalkd), which talk calls, and comsat, which tells biff(1)'s users
of new mail.

Left out: at and batch, whose jobs FreeBSD's atrun(8) runs from
cron(8). cron, atrun and lock call PAM unconditionally; Fedora has
PAM's headers only in the pam-devel package, which the workstation
does not have, so they wait for the owner's decision on it.

## What the group needed

- **mail** finds its help and start-up files (`mail.rc`) and ex and
  less below the install root (a recorded patch to `pathnames.h`).
  FreeBSD's `mail.rc` hides the `Status:` header; without it mail
  printed it.
- **write** names `FIODGNAME` among the ioctls its sandbox allows.
- **tip and cu** raise and drop DTR with FreeBSD's `TIOCSDTR` and
  `TIOCCDTR`; on Linux a header for their directories turns them
  into `TIOCMBIS` and `TIOCMBIC` with `TIOCM_DTR`
  (`compat/override/compat/tip_dtr.h`), and `SIGEMT`, with which
  tip's two processes signal each other, is `SIGUSR1`.
- **talk and talkd** set the length of the socket addresses they
  fill in (`sin_len`, `sa_len`), which Linux's addresses lack; four
  recorded patches set them only where the field exists. The lengths
  given to the system calls are `sizeof` the structure, as before.
  Their protocol header is FreeBSD's `<protocols/talkd.h>`, whose
  `struct tsockaddr` glibc's copy calls `struct osockaddr`
  (`compat/include/common/protocols/talkd.h`). talk links the host's
  ncurses, as vi does.

## Test results

See the end of this file for the numbers of the latest run.
