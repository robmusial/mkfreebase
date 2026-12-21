# The ssh group

Built 2026-12-20 and 2026-12-21 on the Fedora workstation. The group
is `groups/ssh`: FreeBSD's OpenSSH (`crypto/openssh`, built from
`secure/`), added by the owner on 2026-12-20 for a userland that
stands alone.

## Contents

ssh (slogin), scp, sftp, ssh-agent, ssh-add, ssh-keygen,
ssh-keyscan and sshd, and the programs they run: sftp-server,
ssh-keysign, ssh-pkcs11-helper, sshd-session and sshd-auth. The
libraries they link are built static: FreeBSD's libssh, libldns,
libwrap (tcp_wrappers), libblocklist and, on Linux, libbsm.

Left out:

- **GSSAPI authentication,** which needs Kerberos 5; FreeBSD's
  Heimdal is item 39 of Phase 10.
- **ssh-sk-helper and security key support,** which use FreeBSD's
  libfido2 over its libusb, which needs FreeBSD's kernel.
- **The whole group on macOS:** stock macOS has no OpenSSL headers,
  and FreeBSD's `WITHOUT_OPENSSL` build leaves out OpenSSH as well.
  With OpenSSL's headers installed the group is built there too.

## What the group needed

- **FreeBSD's `config.h` for OpenSSH,** patched to include
  `compat/override/crypto/openssh/mkfb_openssh.h` at its end, which
  turns off what the host lacks. The thirteen directories share the
  patch through symbolic links.
- **Paths:** the configuration and host keys are in `etc/ssh`, and
  the programs ssh and sshd run in `usr/libexec`, below the install
  root.
- **The static libraries in `secure/lib`** are staged before the
  programs, as those in `lib/` are (2026-12-21); before that the
  programs on Linux did not link.
- **sshd's sandbox** is FreeBSD's Capsicum: cap_enter(2) fails with
  ENOSYS off FreeBSD, as on a FreeBSD kernel without Capsicum, and
  sshd runs its privilege separation processes without a sandbox.
  BSM audit fails with ENOSYS on Linux, as on a FreeBSD kernel
  without `options AUDIT`, and sshd records nothing.
- **Host names:** as on FreeBSD, ssh replaces a host name without a
  dot by its canonical name before it looks it up in `known_hosts`
  (checked on the FreeBSD virtual machine).

## Test results

FreeBSD has no tests in `secure/` for these programs (OpenSSH's own
regression tests are not part of FreeBSD's build). Checked by hand on
Fedora (2026-12-21): `ssh -V` reports OpenSSH 10.6p2 with the host's
OpenSSL; ssh-keygen creates and fingerprints an ed25519 key; `sshd
-t` accepts a configuration with that host key.
