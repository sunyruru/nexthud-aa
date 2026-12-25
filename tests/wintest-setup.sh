#!/bin/bash
# tests/test_install_win.ps1: a made-up head unit (as tests/test_install_pc.sh makes it); prints its folder
set -e
T=$(mktemp -d /tmp/nha-win.XXXX)
R=$T/root
mkdir -p $T/bin $R/bin $R/opt/aa $R/var/opt/hmi/data/rw/Plugins $R/dev/shmem $R/fs/sda1/opt
printf '#!/bin/sh\n[ "$1" = -n ] && echo hu-omap || /bin/uname "$@"\n' > $T/bin/uname
printf '#!/bin/sh\n[ "$1" = -p ] && echo "$2 0"\nexit 0\n' > $T/bin/pidin
chmod +x $T/bin/*
printf '#!/bin/sh\necho start\n' > $R/bin/start_screen.sh
printf 'x NBT_KOMBI_NAV_HOST x\n' > $R/opt/aa/nbt-aad
printf 'NBT_FOO=1\n' > $R/opt/aa/nbt-aad.env
cp $R/bin/start_screen.sh $T/ss.orig
echo $T
