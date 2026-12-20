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

## Test results

See the end of this file for the numbers of the latest run.
