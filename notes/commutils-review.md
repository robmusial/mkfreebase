# The commutils group

Built 2026-12-20 on the Fedora workstation and the MacBook. The group
is `groups/commutils`: FreeBSD's tools for mail, serial lines,
messages to other users and logins.

## Contents

mail (Mail, mailx), from, msgs, write, wall, talk, last, lastlogin,
logins, tip and cu, chat and ssh-copy-id; and two daemons: talkd
(ntalkd), which talk calls, and comsat, which tells biff(1)'s users
of new mail.

At first left out: at and batch, whose jobs FreeBSD's atrun(8) runs
from cron(8). They were added in revision 3, in the sysutils group
(`notes/sysutils-review.md`). cron, atrun and lock call PAM
unconditionally; PAM is a build option, so they are built only where
PAM's headers are (on Fedora, with the pam-devel package).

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
- **macOS** (first built there 2026-12-20): mail, msgs and talk call
  ioctl(2), which FreeBSD's `<sys/ioccom.h>` declares and macOS's
  does not (`compat/include/darwin/sys/ioccom.h`); write's
  `FIODGNAME` (now in the common headers); tip has functions named
  send() and sendfile(), which macOS's `<sys/socket.h>`, reached
  through `<sys/ioctl.h>`, declares as well
  (`compat/override/compat/tip_socket.h`).
- **talk and talkd** set the length of the socket addresses they
  fill in (`sin_len`, `sa_len`), which Linux's addresses lack; four
  recorded patches set them only where the field exists. The lengths
  given to the system calls are `sizeof` the structure, as before.
  Their protocol header is FreeBSD's `<protocols/talkd.h>`, whose
  `struct tsockaddr` glibc's copy calls `struct osockaddr`
  (`compat/include/common/protocols/talkd.h`). talk links the host's
  ncurses, as vi does.

## Test results

FreeBSD's tests (2026-12-20): mail's 4 cases; 3 pass, and
`mailx_sigint_interactive` fails on Fedora: it needs mail to write
`dead.letter` after an interrupt at a terminal the test sets up.
On macOS all 4 pass.

The project's own cases: 3, recorded on FreeBSD 15.2, for from, mail
and talk. They pass on both hosts.

## Results on 2026-12-21

Built from the repository (`main`, the state prepared for revision
4) on both hosts, with every group installed below one root.

| Host | Cases | Passed | Failed | Skipped | Expected failures | Broken | Recorded cases passed |
|---|---|---|---|---|---|---|---|
| Fedora | 4 | 3 | 1 | 0 | 0 | 0 | 3 of 3 |
| macOS | 4 | 4 | 0 | 0 | 0 | 0 | 3 of 3 |
