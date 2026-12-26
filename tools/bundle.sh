#!/bin/bash
# The install files alone, for another computer: out/nexthud-aa-install-<version>.zip with 02_Install.cmd, tools/install.ps1,
# tools/install.sh, tools/unit.sh, the built package (out/package/CarPlayMenu) and the guide, in the same folders (the installers
# find them from their own place), and the package again under "USB에 복사/nexthud-aa/plugin" for the menu's USB update.
# And the same in each other language of lang/ (tools/lang.py): out/nexthud-aa-install-<version>-en.zip
#   tools/bundle.sh [zip]      (after tools/package.sh)
set -e
cd "$(dirname "$0")/.."
[ -s out/package/CarPlayMenu/nexthud-aa.version ] || { echo "No package: run tools/package.sh first."; exit 1; }
V=$(cut -d, -f1 out/package/CarPlayMenu/nexthud-aa.version | sed 's/^nexthud-aa //; s/[^A-Za-z0-9._+-]/_/g')
Z=${1:-out/nexthud-aa-install-$V.zip}
rm -f "$Z"
python3 - "$Z" <<'PY'
import os, re, sys, zipfile
names = ['01_Prepare.cmd', '02_Install.cmd', '03_Repair.cmd', '문제가 생기면.txt', 'tools/install.ps1', 'tools/askpass.cmd', 'tools/prepare.ps1', 'tools/nbt.ps1', 'tools/ui.ps1', 'tools/splash.txt', 'tools/install.sh', 'tools/unit.sh', 'docs/install-ko.md', 'docs/features-ko.md', 'LICENSE', 'NOTICE',
         'out/package/BUILD.txt', 'out/package/hu.dat']
names += sorted({'docs/' + p for n in names if n.startswith('docs/') and n.endswith('.md') for p in re.findall(r'\((img/[^)]+)\)', open(n, encoding='utf-8').read())})  # the guides' pictures
pkg = sorted(os.path.join('out/package/CarPlayMenu', f) for f in os.listdir('out/package/CarPlayMenu'))
top = os.path.basename(sys.argv[1])[:-4]
with zipfile.ZipFile(sys.argv[1], 'w', zipfile.ZIP_DEFLATED) as z:
    for n in names + pkg:
        z.write(n, top + '/' + n)
    for n in pkg:  # the same plugin for the menu's "Install from USB" (update.sh looks for nexthud-aa/plugin on the stick)
        z.write(n, top + '/USB에 복사/nexthud-aa/plugin/' + os.path.basename(n))
    z.write('tools/unit.sh', top + '/USB에 복사/nexthud-aa/unit.sh')  # the install by hand (guide, 12)
    z.writestr(top + '/USB에 복사/NEXTHUD_LOG/', '')  # where the menu's "Save logs to USB" writes (made by it when missing)
PY
echo "$Z ($(du -k "$Z" | cut -f1) KB)"
for l in lang/*/install.txt; do python3 tools/lang.py installer "$(basename "$(dirname "$l")")" "$Z"; done
