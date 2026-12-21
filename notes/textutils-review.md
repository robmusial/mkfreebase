# The textutils group

The second group of roadmap step 22, built 2026-12-20 on the Fedora
workstation and the MacBook. The group is `groups/textutils`:
FreeBSD's tools that search, edit, compare and lay out text.

## Contents

Programs: ed, GNU diff3 (as FreeBSD 15.2 builds it, `MK_GNU_DIFF`),
apply, asa, awk (the one true awk), cmp, col, colrm, column, diff,
getopt, grep with its links (egrep, fgrep, rgrep, zgrep and the
others), ident, lam, look, m4, patch, rev, rs, sdiff, sed, soelim,
ul, unifdef, unvis, vis and what. `share/dict` installs FreeBSD's word
lists (web2 and the others), which look(1) reads by default.

Static libraries, staged and never installed: libnetbsd, libopenbsd,
libregex, libsbuf and libdiff (FreeBSD's diff engine, from
`contrib/libdiff`).

## What the group needed

- **FreeBSD's sed as a build tool:** pax's tests run sed scripts
  that GNU sed reads differently (an empty script), so FreeBSD's sed
  is built with install, mtree, mktemp and gencat before the
  programs.
- **On Linux:**
  - `fgetwln(3)` (rev);
  - FreeBSD's `scandir(3)` family and `fdclosedir(3)` for libmkfb's
    `struct dirent` (diff);
  - `recallocarray(3)` (diff, libdiff);
  - FreeBSD's process descriptors, `pdfork(2)` and the others, which
    diff uses for its `-l` pager (`compat/procdesc.c`);
  - FreeBSD's `SIGSTKSZ` (GNU diff3's stack overflow handler);
  - `splice` is a function in glibc and a variable name in diff.
- **On macOS:**
  - GNU diff3's configure result names five `*_unlocked` stdio
    functions that macOS lacks, and its `c-stack.c` includes
    `<ucontext.h>`, which macOS refuses without `_XOPEN_SOURCE`
    (`compat/override/gnu/usr.bin/diff3/config.h`);
  - libdiff's own `strlcpy` declaration meets Apple's fortified
    `<string.h>`;
  - Apple's `fgetwln(3)` returns the part of a line before an invalid
    byte where FreeBSD's fails; libmkfb's is used instead (rev).
- **`O_NOFOLLOW` on a symbolic link:** FreeBSD fails with `EMLINK`,
  Linux and macOS with `ELOOP` (cmp's tests); libmkfb maps it.
- **Paths below the install root:** diff's `-l` runs
  `/usr/bin/pr`, sdiff runs `/usr/bin/diff`, GNU diff3 runs
  `/usr/bin/diff` and look reads `/usr/share/dict/words`. Three
  recorded patches and a define in `mk/mkfb.post.mk` move them below
  the root.

## Test results

FreeBSD's tests (2026-12-20):

| Host | Cases | Passed | Failed | Broken | Skipped |
|---|---|---|---|---|---|
| Fedora x86_64 | 368 | 360 | 5 | 1 | 1 |
| macOS arm64, plain `PATH` | 368 | 363 | 3 | 0 | 1 |

One case on each host is an expected failure of FreeBSD's
(`zgrep_recursive`), and unifdef's `lastline` is skipped by
FreeBSD's own test.

The failures come from the hosts, not from the programs:

- **apply `legacy_test` 01** (Fedora): builds one argument of more
  than 128 KiB, which Linux refuses for a single argument
  (`MAX_ARG_STRLEN`).
- **diff `prleak`** (Fedora, broken): sets `ulimit -u` low, which on
  Linux counts all of the user's processes, so the test cannot
  start.
- **grep `gnuext` and `xflag_emptypat`** (both hosts): read
  `/COPYRIGHT`, which only FreeBSD has.
- **sed `inplace_race`** (Fedora): renames files while another sed
  reads the directory; on btrfs the directory listing then shows a
  file twice. GNU sed fails the same way.
- **sed `multi_test` 7.7** (both hosts): reads
  `/usr/share/dict/words` of the system, not of the install root.

The project's own cases: 8 (`tests/bin/ed`, `tests/gnu/usr.bin/diff3`,
colrm, getopt, look, rev, vis with unvis, what), which pass on both
hosts.

## Results on 2026-12-21

Built from the repository (`main`, the state prepared for revision
4) on both hosts, with every group installed below one root.

| Host | Cases | Passed | Failed | Skipped | Expected failures | Broken | Recorded cases passed |
|---|---|---|---|---|---|---|---|
| Fedora | 420 | 412 | 5 | 1 | 1 | 1 | 11 of 11 |
| macOS | 420 | 415 | 3 | 1 | 1 | 0 | 11 of 11 |
