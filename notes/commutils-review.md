# The commutils group

Built 2026-12-20 on the Fedora workstation and the MacBook. The group
is `groups/commutils`: FreeBSD's tools for mail, serial lines,
messages to other users and logins.

## Contents

mail (Mail, mailx), from, msgs, write, wall, last, lastlogin, logins,
tip and cu, chat and ssh-copy-id.

Left out: at and batch, whose jobs FreeBSD's atrun(8) runs from
cron(8).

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

## Test results

See the end of this file for the numbers of the latest run.
