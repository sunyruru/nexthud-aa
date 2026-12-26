# tools/install.ps1 (02_Install.cmd) against a made-up head unit in WSL: a stand-in ssh (tests/fake-ssh.ps1) runs each remote
# command there, so the whole Windows side runs: send and compare, the copies before, unit.sh, the backup fetch, HUD off at the
# first install, status, hud-on, uninstall. Not covered: ssh itself and its login (test_login_win.ps1), the ENET address checks.
#   powershell -NoProfile -ExecutionPolicy Bypass -File tests\test_install_win.ps1     (after tools/package.sh)
param([int]$Part = 0)  # 1 and 2 can run at the same time (each its own made-up head unit); 0 = both
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.Encoding]::UTF8  # install.ps1 writes UTF-8
[Console]::InputEncoding = [Text.Encoding]::UTF8   # as 02_Install.cmd's chcp 65001 (a byte order mark on ssh's stdin, seen in a car)
$repo = Split-Path -Parent $PSScriptRoot
$wrepo = '/mnt/' + $repo.Substring(0, 1).ToLower() + ($repo.Substring(2) -replace '\\', '/')  # D:\x -> /mnt/d/x
function Wsl([string]$c) { $o = wsl.exe -d Ubuntu-22.04 -u root -- bash -c $c; if ($LASTEXITCODE -ne 0) { return $null }; "$o" }
$T = (Wsl "bash $wrepo/tests/wintest-setup.sh").Trim()
$R = "$T/root"
$P = "$R/var/opt/hmi/data/rw/Plugins/CarPlayMenu"
$local = Join-Path $env:TEMP "nha-win-backups-$PID"
$env:NHA_SSH = Join-Path $PSScriptRoot 'fake-ssh.ps1'
$env:NHA_HOST = 'made-up'
$env:NHA_ROOT = $R
$env:NHA_STAGE = "$R/fs/sda1/opt/nexthud-aa-upload"
$env:NHA_SSH_LOG = "$T/ssh.log"
$env:NHA_TBIN = "$T/bin"
$env:NHA_LOCAL_BACKUPS = $local
$env:NHA_NBT = "$local-nbt"; $env:NHA_NBT_API = 'http://127.0.0.1:9/none'  # no internet; a made-up nbt-aad release already here
. (Join-Path $repo 'tools\nbt.ps1')
New-Item -ItemType Directory -Force "$env:NHA_NBT\v9.9.9" | Out-Null
foreach ($f in @('nbt-aad', 'kombi-player') + $NbtFiles) { [IO.File]::WriteAllText("$env:NHA_NBT\v9.9.9\$f", "v9.9.9 $f") }
$wnbt = (Wsl "wslpath '$env:NHA_NBT'").Trim()
$fails = 0
function Check([string]$what, [bool]$c) { if ($c) { Write-Host "  ok: $what" } else { Write-Host "  FAILED: $what"; $script:fails++; ("$script:last" -split "`n" | Select-Object -Last 45) | ForEach-Object { Write-Host "    | $_" } } }
function Act([string]$a) {
  $out = & powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $repo 'tools\install.ps1') -Action $a 2>&1 | Out-String
  $script:last = $out
  $LASTEXITCODE -eq 0
}
function Menu([string]$keys) {  # the menu as a person uses it: the answers on stdin
  # from a file: a pipe puts a byte order mark before the first answer when the test has no console of its own
  [IO.File]::WriteAllText("$env:NHA_NBT\keys", $keys)
  $script:last = cmd.exe /c "powershell.exe -NoProfile -ExecutionPolicy Bypass -File $repo\tools\install.ps1 < $env:NHA_NBT\keys 2>&1" | Out-String
}
try {
if ($Part -ne 2) {
  Write-Host '0. the menu on a head unit without it'
  Menu "1`nn`n0`n"
  Check 'says not installed, offers the first install' ($last -match '설치 안 됨' -and $last -match '\[1\] 처음 설치' -and $last -match 'nbt-aad\(안드로이드 오토\) 있음')
  Check 'asks before installing, n changes nothing' ($last -match '헤드유닛에서 바뀌는 것' -and $last -match '이미 있는 nbt-aad 프로그램' -and $null -ne (Wsl "test ! -e $P"))
  Write-Host '1. install (the first)'
  Check 'exit 0' (Act install)
  if ($fails) { Write-Host $last }
  Check 'plugin in place, same as the package' ($null -ne (Wsl "diff -r $wrepo/out/package/CarPlayMenu $P"))
  Check 'HUD off at the first install' ($null -ne (Wsl "test -f $R/var/opt/hmi/data/rw/carplaymenu/nexthud_off"))
  Check 'every file read back (all in one login)' ($null -ne (Wsl "grep '^ */bin/cat .*upload/unit.sh ' $T/ssh.log | grep -o 'nexthud-aa-upload/' | wc -l | grep -qx 17"))
  Check 'progress shown, unit.sh in Korean' ($last -match '보내는 중 17/17' -and $last -match '점검 통과' -and $last -notmatch 'Checks passed')
  Check 'copies before, here' ((Test-Path "$local\*-install-before\bin\start_screen.sh") -and (Select-String -Quiet 'absent  /var/opt/hmi/data/rw/Plugins/CarPlayMenu' "$local\*-install-before\manifest.txt"))
  Check "the head unit's backup folder, here" (Test-Path "$local\*-install-unit\operation.log")
  Check 'stage removed' ($null -ne (Wsl "test ! -e $R/fs/sda1/opt/nexthud-aa-upload"))
  Check 'next step said' ($last -match '헤드유닛을 재시작해야 적용됩니다')
  Write-Host '2. status'
  Check 'exit 0' (Act status)
  Check 'shows the install' ($last -match 'plugin: installed' -and $last -match 'boot hook: 1 line')
  Check 'Korean summary' ($last -match '요약' -and $last -match 'NEXTHUD-AA 설치됨' -and $last -match 'HUD 꺼짐')
  Check 'coding: not known before a restart' ($last -match '코딩 여부는 아직 모름')
  Write-Host '2b. the menu: installed, same version, HUD off'
  Menu "0`n"
  Check 'state and the re-install line' ($last -match '설치됨, HUD 꺼짐' -and $last -match '다시 설치 \(같은 버전' -and $last -match '\[5\] 제거')
  Write-Host '2c. [6] one file, nothing secret in it, the car unchanged'
  [void](Wsl "printf '%s\n' '  Build: v1.9.133 (x)' '[Wireless] passphrase: SECRETWORD' '[KombiNav] turn 3 AA:BB:CC:DD:EE:FF' > $R/dev/shmem/nbt-aad.log")
  [void](Wsl "printf '%s\n' 'have=1' 'lat=1234567' 'lon=7654321' > $R/dev/shmem/nexthud.state; printf '%b\n' 'GPS {\042latitude\042:12.34567,\042longitude\042:76.54321}' > $R/dev/shmem/carplaymenu.log")
  Menu "6`n`n0`n"
  $d = @(Get-ChildItem "$local\NEXTHUD-AA 진단 *.txt")[0]
  $dt = if ($d) { Get-Content -Raw -Encoding UTF8 $d.FullName } else { '' }
  Check 'the file, with the head unit, the logs and the earlier windows' ($dt -match 'plugin: installed' -and $dt -match 'start_screen.sh' -and $dt -match 'v1\.9\.133' -and $dt -match '설치 창의 기록' -and $dt -match '보내는 중')
  Check 'no position' ($dt -match '위치 가림' -and $dt -match 'have=1' -and $dt -notmatch '1234567|7654321|12\.34567|76\.54321')
  Check 'no passphrase, no address, no login' ($dt -and $dt -notmatch 'SECRETWORD' -and $dt -notmatch 'AA:BB:CC' -and -not $dt.Contains([Text.Encoding]::ASCII.GetString([byte[]]@([Convert]::FromBase64String((Get-Content -Raw (Join-Path $repo 'out\package\hu.dat')).Trim()) | ForEach-Object { $_ -bxor 0x5a }))))
  Check 'stage removed' ($null -ne (Wsl "test ! -e $R/fs/sda1/opt/nexthud-aa-upload"))
  Write-Host '2d. the login refused while the state is read: said so, not "not installed"'
  $env:NHA_DENY = '^/bin/ksh'; Menu "0`n"; $env:NHA_DENY = ''
  Check 'said that it could not be read' ($last -match '상태를 읽지 못했습니다' -and $last -notmatch '설치 안 됨')
  Write-Host '2e. the head unit not reached: what it nearly always is'
  $env:NHA_DROP = '1'; Menu "0`n"; $env:NHA_DROP = ''
  Check 'cable, SSH and the phone said' ($last -match 'ENET 케이블이 빠짐' -and $last -match 'Enable SSH' -and $last -match '휴대폰 인터넷이 끊김' -and $last -notmatch '\[1\] ')
  Write-Host '2f. [7] restart: n, no tool, a tool that fails, the tool'
  $c = "$R/opt/car/bin/OnOffDSICommander"; $k = "$R/opt/core/bin/OnOffDSICommander"
  Menu "7`nn`n0`n"
  Check 'n: back to the menu' (([regex]::Matches($last, '\[7\] 헤드유닛 재시작')).Count -eq 2 -and $last -notmatch '==> 헤드유닛 재시작')
  Menu "7`ny`n`n0`n"
  Check 'no tool: libcpreboot.so tried, then the volume button said' ($last -match 'libcpreboot\.so' -and $last -match '볼륨 버튼을 약 30초' -and $last -notmatch '헤드유닛이 재시작합니다' -and $last -notmatch 'ENET 케이블이 빠짐')
  [void](Wsl "mkdir -p $R/opt/car/bin $R/opt/core/bin; printf '#!/bin/sh\nexit 1\n' > $c; printf '#!/bin/sh\necho \`$1 \`$LD_LIBRARY_PATH | cut -c1-21 >> $T/asked\npkill -9 -f restart=begin\n' > $k; chmod +x $c $k")
  Menu "7`ny`n0`n"
  Check 'asked once, with ecureset only and its libraries; it went down; SSH said' ($last -match '헤드유닛이 재시작합니다' -and $last -match 'SSH가 꺼집니다' -and $null -ne (Wsl "echo ecureset /opt/car/lib | diff - $T/asked"))
  [void](Wsl "rm -r $R/opt/car $R/opt/core")
  Write-Host '3. hud-on'
  Check 'exit 0' (Act hud-on)
  Check 'switch removed' ($null -ne (Wsl "test ! -e $R/var/opt/hmi/data/rw/carplaymenu/nexthud_off"))
  Write-Host '4. install again (an update), every 5th login lost: the HUD stays on'
  $env:NHA_DROP = '5'; $done = Act install; $env:NHA_DROP = ''
  Check 'exit 0, tried again by itself' ($done -and $last -match '다시 시도합니다')
  if (-not $done) { Write-Host $last }
  Check 'switch still off' ($null -ne (Wsl "test ! -e $R/var/opt/hmi/data/rw/carplaymenu/nexthud_off"))
  Write-Host '4a. cut while unit.sh runs: do not restart, wait; then the usual causes'
  $env:NHA_CUT = 'unit\.sh install'; $done = Act install; $env:NHA_CUT = ''
  Check 'said, no success, no restart offered' (-not $done -and $last -match '재시작하지 말고, 1분 뒤에' -and $last -match 'ENET 케이블이 빠짐' -and $last -notmatch '설치 완료|나중에 메뉴 \[7\]')
  Write-Host '4b. the emergency file: our line out, the plugin left'
  $script:last = "y`nn`n" | & powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $repo 'tools\install.ps1') -Action restore 2>&1 | Out-String
  Check 'start_screen.sh as before' ($last -match '시동 파일을 확인했습니다' -and $last -match '나중에 메뉴 \[7\]' -and $null -ne (Wsl "diff $R/bin/start_screen.sh $T/ss.orig && test -d $P"))
  Check 'installed again after it' (Act install)
  Write-Host '5. uninstall from the menu (asked first)'
  Menu "5`ny`nn`n`n0`n"
  Check 'asked, then removed' ($last -match '원래 HUD 화살표로 돌아갑니다' -and $last -match '제거 완료')
  Check 'plugin gone, start_screen.sh as before' ($null -ne (Wsl "test ! -e $P && diff $R/bin/start_screen.sh $T/ss.orig"))
}
if ($Part -ne 1) {
  Write-Host '6. a CarPlay NEXTHUD there: replaced, back after the uninstall'
  [void](Wsl "mkdir -p $P && echo x > $P/CarPlayMenu.manifest && sed -i '1a x   # CarPlayMenu boot hook' $R/bin/start_screen.sh && cp $R/bin/start_screen.sh $T/ss.cp")
  Menu "1`ny`n`nn`n`n0`n"
  Check 'said, then installed, HUD off' ($last -match '보관하고 바꿉니다' -and $last -match '설치 완료' -and $null -ne (Wsl "diff -r $wrepo/out/package/CarPlayMenu $P && test -f $R/var/opt/hmi/data/rw/carplaymenu/nexthud_off"))
  Check 'offered the newer nbt-aad; Enter left it' ($last -match '받아 둔 nbt-aad v9\.9\.9' -and $null -ne (Wsl "! grep -q v9.9.9 $R/opt/aa/nbt-aad"))
  Check 'uninstall: theirs is back' ((Act uninstall) -and $null -ne (Wsl "diff $R/bin/start_screen.sh $T/ss.cp && test -f $P/CarPlayMenu.manifest && test ! -e $P/boot.sh"))
  [void](Wsl "rm -rf $P; cp $T/ss.orig $R/bin/start_screen.sh; cp $R/opt/aa/nbt-aad.env $T/env.no")
  Write-Host '6b. a CarPlay NEXTHUD installed over ours: said, [5] takes our settings out and leaves theirs (issue 9)'
  [void](Act install)
  [void](Wsl "rm -rf $P; mkdir -p $P; echo theirs > $P/CarPlayMenu.manifest; cp $T/ss.orig $R/bin/start_screen.sh")
  Menu "5`ny`nn`n`n0`n"
  Check 'said, asked, removed' ($last -match '설정이 남아 있어' -and $last -match '제거 완료')
  Check 'nbt-aad.env as before, theirs left' ($null -ne (Wsl "diff $R/opt/aa/nbt-aad.env $T/env.no && grep -q theirs $P/CarPlayMenu.manifest"))
  Check 'then not said any more' ($last -match '(?s)제거 완료.*NEXTHUD-AA 설치 안 됨' -and $last -notmatch '(?s)제거 완료.*설정이 남아 있어')
  [void](Wsl "rm -rf $P; cp $T/ss.orig $R/bin/start_screen.sh")
  Write-Host '7. a car with nothing: 1, y and both are in'
  [void](Wsl "rm -rf $R/opt/aa $R/var/opt/aa/kombi-nav")
  Menu "1`ny`nn`n`n0`n"
  $h = "$R/opt/hmi/ID5/data/ro/Plugins/NbtAad"
  Check 'nbt-aad said, sent and installed as released' ($last -match 'nbt-aad\(안드로이드 오토\) 없음: v9\.9\.9' -and $last -match '보내는 중 24/24' -and $null -ne (Wsl "diff $R/opt/aa/nbt-aad $wnbt/v9.9.9/nbt-aad && diff $R/opt/aa/kombi-player $wnbt/v9.9.9/kombi-player && diff $h/libNbtAad.so $wnbt/v9.9.9/libNbtAad.so && ls $h | wc -l | grep -qx 5"))
  Check 'NEXTHUD-AA too, Show navigation on, the first steps said' ($last -match '휴대폰 블루투스를' -and $null -ne (Wsl "diff -r $wrepo/out/package/CarPlayMenu $P && test -f $R/var/opt/aa/kombi-nav"))
  Check 'its version said' ($last -match '있음 \(v9\.9\.9\)')
  Write-Host '8. a hand install, updated when asked for'
  [void](Wsl "echo old > $R/opt/aa/nbt-aad")
  Menu "1`ny`ny`nn`n`n0`n"
  Check 'updated, the one before kept' ($null -ne (Wsl "diff $R/opt/aa/nbt-aad $wnbt/v9.9.9/nbt-aad && grep -qx old $R/opt/aa/nbt-aad.nha-old"))
  Write-Host '9. no nbt-aad in the car or here: NEXTHUD-AA goes in all the same'
  [void](Wsl "rm -rf $R/opt/aa $P; cp $T/ss.orig $R/bin/start_screen.sh")
  Rename-Item "$env:NHA_NBT\v9.9.9" later
  Menu "1`ny`nn`n`n0`n"
  Check 'said, installed' ($last -match "받아 둔 것도 없습니다. 인터넷이 될 때 '01_Prepare.cmd'" -and $last -match '설치 완료' -and $null -ne (Wsl "diff -r $wrepo/out/package/CarPlayMenu $P"))
}
} finally {
  [void](Wsl "rm -rf $T")
  Remove-Item -Recurse -Force $local, "$local-drops", "$local-nbt" -ErrorAction SilentlyContinue
}
if ($fails) { Write-Host "test_install_win: $fails failed"; exit 1 }
Write-Host 'test_install_win: OK'
