# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# NEXTHUD-AA (01_Prepare.cmd), at home before going to the car: is this laptop ready, and shortcuts on the desktop. Changes no
# Windows setting: what is off is said, with how to turn it on.   Tests: NHA_DESKTOP (a folder instead of the desktop).
$ErrorActionPreference = 'Stop'
try { [Console]::OutputEncoding = [Text.Encoding]::UTF8 } catch {}
$Root = Split-Path -Parent $PSScriptRoot
$Desk = if ($env:NHA_DESKTOP) { $env:NHA_DESKTOP } else { [Environment]::GetFolderPath('Desktop') }
$script:todo = 0
. (Join-Path $PSScriptRoot 'ui.ps1')
$script:said = @()
function Todo($t) { Note $t; Ui-Mark warn; $script:said += $t; $script:todo++ }

Ui-Clear
Write-Host ''
Write-Host 'NEXTHUD-AA 노트북 준비 (차에 가기 전에)' -ForegroundColor White
Write-Host ''
Write-Host '  차에 안드로이드 오토(nbt-aad)가 이미 있나요? (iDrive의 미디어/라디오에 Android Auto가 있으면 있는 것입니다)' -ForegroundColor White
$have = (Read-Host '  있으면 y, 없거나 모르면 Enter') -eq 'y'
Ui-Open 'NEXTHUD-AA   노트북 준비' @('Windows의 ssh', '바탕화면 바로가기', '안드로이드 오토 받기')
Step 'Windows의 ssh'
Get-ChildItem -Recurse -File $Root | Unblock-File -ErrorAction SilentlyContinue  # downloaded: no warning at each start
if (Get-Command ssh.exe -ErrorAction SilentlyContinue) { Ok 'Windows의 ssh 있음' }
else { Todo 'ssh가 없습니다. Windows 설정 > 앱 > 선택적 기능 > 기능 추가에서 "OpenSSH 클라이언트"를 설치하세요.' }

Step '바탕화면 바로가기'
$w = New-Object -ComObject WScript.Shell
function Shortcut([string]$name, [string]$target) {
  $s = $w.CreateShortcut((Join-Path $Desk "$name.lnk"))
  $s.TargetPath = $target; $s.WorkingDirectory = Split-Path -Parent $target; $s.Save()
}
$ssh = Get-ChildItem -Path (Split-Path -Parent $Root), (Split-Path -Parent (Split-Path -Parent $Root)), "$env:USERPROFILE\Downloads" -Filter 'bavarian-ssh-client*.exe' -File -ErrorAction SilentlyContinue | Select-Object -First 1
if ($ssh) { Shortcut 'BMW 1 SSH 켜기' $ssh.FullName }  # not there: nothing said, getting it is the user's own step (guide, 3)
Shortcut 'BMW 2 NEXTHUD-AA 설치' (Join-Path $Root '02_Install.cmd')
Shortcut 'BMW 3 문제가 생기면' (Join-Path $Root '문제가 생기면.txt')
Shortcut 'BMW 4 비상 복구' (Join-Path $Root '03_Repair.cmd')
Ok '바탕화면에 바로가기를 만들었습니다 (이름이 BMW로 시작)'

# last: on a slow connection it takes minutes, and all else is done by then
Step '안드로이드 오토 받기'
if ($have) { Ok '안드로이드 오토는 받지 않음: 차에 있는 것을 그대로 씁니다' }
else {
  . (Join-Path $PSScriptRoot 'nbt.ps1')
  $nbt = Get-Nbt
  if (-not $nbt.Dir) { Todo "안드로이드 오토(nbt-aad)를 내려받지 못했습니다. 노트북의 인터넷(집 Wi-Fi나 휴대폰 핫스팟)을 확인하고 다시 실행하세요. $($nbt.Why)" }
  else { Ok "안드로이드 오토(nbt-aad) $($nbt.Tag) 받아 둠: 차에 없으면 함께 설치합니다" }
}

$drawn = $Ui.On
Ui-Close
Write-Host ''
if ($drawn) { foreach ($t in $script:said) { Note $t } }  # they may have run out of the box
if ($script:todo) { Write-Host "  위의 [!] $($script:todo)개를 확인하세요. 해결한 뒤 다시 실행하면 확인됩니다." -ForegroundColor Yellow }
else { Write-Host '  준비 끝. ENET 케이블, 충전기, 휴대폰(핫스팟)을 챙기세요.' -ForegroundColor Green }
