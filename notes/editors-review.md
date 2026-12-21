# The editors group

Built 2026-12-20 on the Fedora workstation and the MacBook. The group
is `groups/editors`: FreeBSD's editors, its pager and the manual.

## Contents

vi (nvi, with ex, view, nex, nview), ee (ree, edit), less (more,
zless, lesspipe.sh) and lessecho, man (manpath), mandoc (whatis,
apropos, makewhatis), grdc and resizewin. They link the host's
ncurses (decided 2026-12-19). FreeBSD 15.2's tabs is ncurses' and is
left out with ncurses.

## What the group needed

- **grdc:** FreeBSD's `CLOCK_REALTIME_FAST` and the other `_FAST`
  and `_PRECISE` clock ids (`compat/include/common/time.h`).
- **resizewin:** `<sys/tty.h>`, for the window size.
- **vi's message catalog** is collected by a helper program that a
  directory without a program builds; it links libmkfb too.
- **mandoc** needs FreeBSD's libopenbsd and is compiled with
  incompatible pointer types as warnings, as nmtree is.
- **man** (a recorded patch): its own paths below the install root,
  and the machine from uname(1), since FreeBSD's sysctl(8) is not
  built.
- The recorded cases format pages with `.Os mkfreebase`: mandoc puts
  the system's name and release in the footer otherwise.

## Test results

FreeBSD has no tests for these programs. The project's own cases: 6,
recorded on FreeBSD 15.2 (2026-12-20). They pass on both hosts.

## Results on 2026-12-21

Built from the repository (`main`, the state prepared for revision
4) on both hosts, with every group installed below one root.

| Host | Cases | Passed | Failed | Skipped | Expected failures | Broken | Recorded cases passed |
|---|---|---|---|---|---|---|---|
| Fedora | 0 | 0 | 0 | 0 | 0 | 0 | 6 of 6 |
| macOS | 0 | 0 | 0 | 0 | 0 | 0 | 6 of 6 |

The first tarball of `editors-15.2_4` did not build on either host:
`lib/ncurses/tinfo/Makefile` reads `contrib/ncurses/dist.mk` with a
command while it is parsed (`!=`), and the manifest lacked the file,
since none of the records `scripts/release-files.sh` reads shows
such a file. The script now lists it for `lib/ncurses` directories.
The published tarball builds on both hosts, 10 directories each.
