# The devtools group

Built 2026-12-20 on the Fedora workstation and the MacBook. The group
is `groups/devtools`: FreeBSD's tools for writing programs that are
not the toolchain.

## Contents

lex (flex, with lex++, flex++), yacc (byacc), rpcgen, ctags, indent,
dtc (the device tree compiler), gencat, mkdep, mkstr, xstr, and
FreeBSD's make (bmake, installed as make and bmake) with FreeBSD's
system makefiles, `share/mk`. The compiler, the linker and the
binutils are out of scope (CLAUDE.md); so are the ELF tools elfdump,
elfctl and brandelf. libl and liby are libraries to install, not
programs, and are not here yet.

## What the group needed

- **dtc** is C++ in part: the renames of dirname(3) and basename(3)
  in libmkfb's `<libgen.h>` apply to C only.
- **make** finds its system makefiles in `.../share/mk` and then in
  `/usr/share/mk` below the install root, where `share/mk` installs
  them (`mk/mkfb.post.mk`).
- **The make case** replaces the directory's physical path as well as
  `HOME` in make's messages: on macOS the case's directory is below
  `/var`, a symbolic link to `/private/var`, and make names the
  physical path.

## Test results

FreeBSD's tests (2026-12-20): on Fedora 20 cases, 18 passed. yacc's
`yacc_tests` fails on FreeBSD 15.2 itself: its expected header lacks
the include guard that yacc writes. indent's `backup_suffix` is
broken: it reads `sysctl kern.argmax`, which only FreeBSD's kernel
has. On macOS 19 of the 20 pass;
only `yacc_tests` fails.

The project's own cases: 9, recorded on FreeBSD 15.2, for the
programs without FreeBSD tests. They pass on both hosts.

## Results on 2026-12-21

Built from the repository (`main`, the state prepared for revision
4) on both hosts, with every group installed below one root.

| Host | Cases | Passed | Failed | Skipped | Expected failures | Broken | Recorded cases passed |
|---|---|---|---|---|---|---|---|
| Fedora | 87 | 18 | 1 | 67 | 0 | 1 | 9 of 9 |
| macOS | 87 | 19 | 1 | 67 | 0 | 0 | 9 of 9 |
