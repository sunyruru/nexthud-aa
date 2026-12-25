# An install zip in another language (tools/lang.py installer) against the made-up head unit of test_install_win.ps1: the same
# work is done, and no Korean is shown or written. The messages' own sense is not checked.
#   powershell -NoProfile -ExecutionPolicy Bypass -File tests\test_install_lang.ps1 <the extracted folder>
param([Parameter(Mandatory)][string]$Dir, [int]$Part = 0)  # 1, 2 and 3 can run at the same time (each its own made-up head unit); 0 = all
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.Encoding]::UTF8
[Console]::InputEncoding = [Text.Encoding]::UTF8
$tests = if ($env:NHA_TESTS) { $env:NHA_TESTS } else { $PSScriptRoot }
function W([string]$p) { '/mnt/' + $p.Substring(0, 1).ToLower() + ($p.Substring(2) -replace '\\', '/') }
function Wsl([string]$c) { $o = wsl.exe -d Ubuntu-22.04 -u root -- bash -c $c; if ($LASTEXITCODE -ne 0) { return $null }; "$o" }
$Dir = (Resolve-Path $Dir).Path
$T = (Wsl "bash $(W $tests)/wintest-setup.sh").Trim()
$R = "$T/root"; $P = "$R/var/opt/hmi/data/rw/Plugins/CarPlayMenu"; $pkg = "$(W $Dir)/out/package/CarPlayMenu"
$local = Join-Path $env:TEMP "nha-lang-$PID"
$env:NHA_SSH = Join-Path $tests 'fake-ssh.ps1'; $env:NHA_HOST = 'made-up'; $env:NHA_ROOT = $R
$env:NHA_STAGE = "$R/fs/sda1/opt/nexthud-aa-upload"; $env:NHA_SSH_LOG = "$T/ssh.log"; $env:NHA_TBIN = "$T/bin"
$env:NHA_LOCAL_BACKUPS = $local; $env:NHA_NBT = "$local-nbt"; $env:NHA_NBT_API = 'http://127.0.0.1:9/none'; $env:NHA_DESKTOP = "$local-desk"
New-Item -ItemType Directory -Force "$env:NHA_NBT\v9.9.9", $env:NHA_DESKTOP | Out-Null
. (Join-Path $Dir 'tools\nbt.ps1')
foreach ($f in @('nbt-aad', 'kombi-player') + $NbtFiles) { [IO.File]::WriteAllText("$env:NHA_NBT\v9.9.9\$f", "v9.9.9 $f") }
$fails = 0; $all = ''
function Check([string]$what, [bool]$c) { if ($c) { Write-Host "  ok: $what" } else { Write-Host "  FAILED: $what"; $script:fails++; ("$script:last" -split "`n" | Select-Object -Last 40) | ForEach-Object { Write-Host "    | $_" } } }
function Answer([string]$file, [string]$keys) {
  [IO.File]::WriteAllText("$env:NHA_NBT\keys", $keys)
  $script:last = cmd.exe /c "powershell.exe -NoProfile -ExecutionPolicy Bypass -File ""$Dir\tools\$file"" < ""$env:NHA_NBT\keys"" 2>&1" | Out-String
  $script:all += $script:last
}
try {
  if ($Part -in 0, 1) {
  Answer 'prepare.ps1' "`n"
  $lnk = @(Get-ChildItem $env:NHA_DESKTOP -Filter *.lnk)
  $w = New-Object -ComObject WScript.Shell
  Check 'prepare: shortcuts to files that are there' ($lnk.Count -ge 3 -and -not ($lnk | Where-Object { -not (Test-Path $w.CreateShortcut($_.FullName).TargetPath) }))
  $env:NHA_DROP = '1'; Answer 'install.ps1' "0`n"; $env:NHA_DROP = ''
  Check 'not reached: said, no menu' ($last -notmatch '\[1\] ' -and $last -match 'ENET')
  Answer 'install.ps1' "6`n`n0`n"
  Check 'diagnostics: one file' (@(Get-ChildItem "$local\NEXTHUD-AA *.txt").Count -eq 1)
  }
  if ($Part -in 0, 2) {
  Answer 'install.ps1' "1`ny`nn`nn`n`n3`n`n0`n"  # install (n: not nbt-aad, n: no restart), HUD on
  Check 'the first install: in place, HUD off, then on' ($null -ne (Wsl "diff -r '$pkg' $P && grep -q 'unit.sh hud-off' $T/ssh.log && test ! -e $R/var/opt/hmi/data/rw/carplaymenu/nexthud_off"))
  }
  if ($Part -in 0, 3) {
  $script:last = & powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$Dir\tools\install.ps1" -Action install 2>&1 | Out-String; $all += $last
  Answer 'install.ps1' "2`n`n5`ny`nn`n`n0`n"  # status, uninstall
  Check 'status asked' ($null -ne (Wsl "grep -q 'unit.sh status' $T/ssh.log"))
  Check 'uninstalled, the start file as before' ($null -ne (Wsl "test ! -e $P && diff $R/bin/start_screen.sh $T/ss.orig"))
  }
  $ko = '[\u1100-\u11ff\u3130-\u318f\uac00-\ud7a3]'
  $text = $all + (@(Get-ChildItem $local -File -ErrorAction SilentlyContinue | ForEach-Object { $_.Name; Get-Content -Raw -Encoding UTF8 $_.FullName }) -join "`n") + ($lnk.Name -join "`n")
  Get-NetIPAddress -AddressFamily IPv4 | ForEach-Object { $text = $text.Replace($_.InterfaceAlias, 'net') }  # the networks' names, in Windows' language
  Get-NetAdapter | ForEach-Object { $text = $text.Replace($_.Name, 'net').Replace($_.InterfaceDescription, 'net') }
  # not ours: what Windows itself writes at the top and the end of a transcript, in its own language
  $left = @($text -split "`r?`n" | Where-Object { $_ -match $ko -and $_ -notmatch '^(Windows PowerShell|시작 시간|종료 시간|사용자 이름|RunAs 사용자|구성 이름|컴퓨터|호스트 응용 프로그램|기록이 시작)' })
  $script:last = $left -join "`n"
  Check 'no Korean shown or written' (-not $left)
  if ($env:NHA_SHOW) { [IO.File]::WriteAllText("$env:NHA_SHOW$Part.txt", $all) }
} finally {
  [void](Wsl "rm -rf $T")
  Remove-Item -Recurse -Force $local, "$local-drops", "$local-nbt", "$local-desk" -ErrorAction SilentlyContinue
}
if ($fails) { Write-Host "test_install_lang: $fails failed"; exit 1 }
Write-Host 'test_install_lang: OK'
