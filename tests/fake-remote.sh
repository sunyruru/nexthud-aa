#!/bin/bash
# tests/fake-ssh.ps1: one remote command of tools/install.ps1, run here on the made-up head unit (NHA_ROOT), with the stand-ins
# for uname and pidin (NHA_TBIN), logged to NHA_SSH_LOG.
export PATH="$NHA_TBIN:$PATH"
echo "$NHA_CMD" >> "$NHA_SSH_LOG"
exec /bin/sh -c "$NHA_CMD"
