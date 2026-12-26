# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# NEXTHUD-AA from a Windows computer (02_Install.cmd, a double click), as tools/install.sh does it from WSL / Linux / macOS: the
# same steps (connect, every file sent with cat and read back to compare, the copies before, tools/unit.sh on the head unit, its
# backup folder fetched), with Windows' own ssh.exe (Windows 10 1809+ / 11). No password to type: the head unit's factory root
# login (out/package/hu.dat, tools/package.sh) goes to ssh through tools/askpass.cmd; only when it is refused is the password asked.
# The head unit's two usual ENET addresses are tried, then whatever else answers on the cable. A head unit without nbt-aad gets the release prepare.ps1 fetched at home too (tools/nbt.ps1); nothing is
# downloaded here.
#   02_Install.cmd                       the menu
#   install.ps1 -Action install|uninstall|status|hud-on|hud-off|diag   one action (tests); restore: 03_Repair.cmd (asks first)
# Tests: NHA_SSH (a stand-in for ssh, .ps1), NHA_HOST, NHA_ROOT, NHA_STAGE, NHA_LOCAL_BACKUPS as in install.sh.
param([string]$Action = '')
$ErrorActionPreference = 'Stop'
try { [Console]::OutputEncoding = [Text.Encoding]::UTF8 } catch {}
# after the cmd's chcp 65001 .NET puts a byte order mark before all that is written to ssh's stdin (files, the state script): none here
try { [Console]::InputEncoding = New-Object Text.UTF8Encoding $false } catch {}

$Root = Split-Path -Parent $PSScriptRoot
$Pkg = Join-Path $Root 'out\package\CarPlayMenu'
$Unit = Join-Path $Root 'tools\unit.sh'
$Login = Join-Path $Root 'out\package\hu.dat'
$R = "$env:NHA_ROOT"
$Stage = if ($env:NHA_STAGE) { $env:NHA_STAGE } else { '/fs/sda1/opt/nexthud-aa-upload' }
$Backups = if ($env:NHA_LOCAL_BACKUPS) { $env:NHA_LOCAL_BACKUPS } else { Join-Path $Root 'backups' }
$Plugin = '/var/opt/hmi/data/rw/Plugins/CarPlayMenu'
. (Join-Path $PSScriptRoot 'nbt.ps1')
. (Join-Path $PSScriptRoot 'ui.ps1')

class Stop : Exception { Stop([string]$m) : base($m) {} }
function Fail($t) { throw [Stop]::new($t) }

# ---- ssh: one process per command, no console (so ssh takes the password from SSH_ASKPASS, also before OpenSSH 8.4)
$script:Host_ = ''
$script:Pw = ''
$script:Ask = ''
$script:On = ''
$script:Lost = $false  # the last try did not reach the head unit (Net-Help)
function Quote([string]$s) {  # one argument for a Windows command line (CommandLineToArgvW's rules)
  if ($s -and $s -notmatch '[\s"]') { return $s }
  $b = New-Object Text.StringBuilder
  [void]$b.Append('"')
  $bs = 0
  foreach ($c in $s.ToCharArray()) {
    if ($c -eq '\') { $bs++; continue }
    if ($c -eq '"') { [void]$b.Append('\' * ($bs * 2 + 1)); [void]$b.Append('"'); $bs = 0; continue }
    if ($bs) { [void]$b.Append('\' * $bs); $bs = 0 }
    [void]$b.Append($c)
  }
  [void]$b.Append('\' * ($bs * 2))
  [void]$b.Append('"')
  $b.ToString()
}
$NoAsk = '로그인을 도와주는 파일(askpass.cmd)이 실행되지 않습니다. 백신이나 회사 PC의 보안 설정이 막았는지 확인하세요. 비밀번호 문제가 아닙니다.'
function AskFile {  # askpass.cmd where ssh can start it: ssh.exe cannot read a path with Korean letters (a user name, issue in 0.6.3)
  $own = Join-Path $PSScriptRoot 'askpass.cmd'
  foreach ($d in $PSScriptRoot, $env:TEMP, $env:PUBLIC, $env:ProgramData) {
    if ($d -notmatch '^[A-Za-z0-9:\\._~-]+$') { continue }
    $f = if ($d -eq $PSScriptRoot) { $own } else { Join-Path $d "nexthud-aa-askpass-$PID.cmd" }
    try {
      if ($f -ne $own) { Copy-Item -Force $own $f }
      $env:NHA_PW = 'a&b!1'
      if ("$(& $f)" -ceq $env:NHA_PW) { return $f }
    } catch {} finally { $env:NHA_PW = $null }
    if ($f -ne $own) { Remove-Item -Force $f -ErrorAction SilentlyContinue }
  }
  Fail $NoAsk
}
function Remote([string]$cmd, [byte[]]$in = $null, [switch]$Live) {  # a connection lost on the way is tried again (not unit.sh itself)
  for ($try = 1; ; $try++) {
    $r = RemoteOnce $cmd $in -Live:$Live
    $script:Lost = $r.Code -eq 255 -and $r.Err -notmatch 'Permission denied|no matching'
    if ($Live -or $r.Code -ne 255 -or $try -ge 3 -or $r.Err -match 'Permission denied|no matching') { return $r }
    Write-Host ''
    Note "연결이 끊겨 다시 시도합니다 ($try/2)"
    Start-Sleep 2
  }
}
$script:Ko = @(  # unit.sh's lines at an install, in Korean on the screen
  @('^Checks passed\.', '점검 통과'),
  @('^Remounting (\S+) read-write.*', '$1 을 잠시 쓰기 가능으로 바꿈 (끝나면 되돌림)'),
  @('^NEXTHUD-AA (install|uninstall); backup: (.+)', '백업: $2'),
  @('^Installed: .*', '파일을 넣고 시동 파일에 한 줄을 더함'),
  @('^Next: restart the head unit.*', ''),
  @('^Replacing CarPlay Advanced.*', '있던 CarPlay용 HUD 프로그램은 보관하고 바꿈 (제거하면 되돌아옴)'),
  @('^Note: no nbt-aad on this.*', '참고: nbt-aad(안드로이드 오토)는 아직 없음'),
  @('^nbt-aad installed.*', 'nbt-aad(안드로이드 오토)도 넣음'),
  @('^The HUD program that was there.*', '전에 있던 CarPlay용 HUD 프로그램을 되돌려 놓음'),
  @('^Rolling back\..*', '되돌리는 중. 끝날 때까지 헤드유닛을 재시작하지 마세요.'),
  @('^Everything is as it was before this run\.', '모두 설치 전 상태로 되돌렸습니다.'))
function Say-Ko([string]$l) {
  foreach ($k in $script:Ko) { if ($l -match $k[0]) { $l = $l -replace $k[0], $k[1]; break } }
  if ($l) { Write-Host "    $l" }
}
function RemoteOnce([string]$cmd, [byte[]]$in = $null, [switch]$Live, [int]$Max = 0) {  # Max: no longer than this many seconds
  $psi = New-Object Diagnostics.ProcessStartInfo
  # the head unit's sshd (OpenSSH 5.2) knows only old MACs, which newer Windows ssh leaves out; no LogLevel=ERROR: it hides why a
  # connection failed; no ssh-dss: OpenSSH 10 refuses the option
  $opts = @('-T', '-o', 'HostKeyAlgorithms=+ssh-rsa', '-o', 'MACs=+hmac-sha1', '-o', 'ConnectTimeout=15', '-o', 'ServerAliveInterval=10', '-o', 'ServerAliveCountMax=3',
            '-o', 'StrictHostKeyChecking=accept-new', '-o', "UserKnownHostsFile=$Backups\known_hosts", '-o', 'NumberOfPasswordPrompts=1',
            "root@$script:Host_", $cmd)
  $args_ = ($opts | ForEach-Object { Quote $_ }) -join ' '
  if ($env:NHA_SSH) { $psi.FileName = 'powershell.exe'; $psi.Arguments = "-NoProfile -ExecutionPolicy Bypass -File $(Quote $env:NHA_SSH) $args_" }
  else { $psi.FileName = 'ssh.exe'; $psi.Arguments = $args_ }
  $psi.UseShellExecute = $false
  $psi.CreateNoWindow = $true
  $psi.RedirectStandardInput = $true
  $psi.RedirectStandardOutput = $true
  $psi.RedirectStandardError = $true
  if ($Live) { $psi.StandardOutputEncoding = [Text.Encoding]::UTF8 }
  $psi.EnvironmentVariables['SSH_ASKPASS'] = $script:Ask
  $psi.EnvironmentVariables['SSH_ASKPASS_REQUIRE'] = 'force'
  $psi.EnvironmentVariables['DISPLAY'] = 'nexthud-aa'
  $psi.EnvironmentVariables['NHA_PW'] = $script:Pw
  $p = [Diagnostics.Process]::Start($psi)
  $err = $p.StandardError.ReadToEndAsync()
  $text = New-Object Text.StringBuilder
  $ms = New-Object IO.MemoryStream
  if ($Live) {
    $p.StandardInput.Close()
    while ($null -ne ($l = $p.StandardOutput.ReadLine())) { Say-Ko $l; [void]$text.AppendLine($l) }
  } else {
    $copy = $p.StandardOutput.BaseStream.CopyToAsync($ms)
    try {  # ssh gone in the middle: its exit code says so below
      if ($in) { $p.StandardInput.BaseStream.Write($in, 0, $in.Length) }
      $p.StandardInput.Close()
    } catch {}
    if ($Max -and -not $p.WaitForExit($Max * 1000)) { try { $p.Kill() } catch {} }
    $copy.Wait()
  }
  $p.WaitForExit()
  [pscustomobject]@{ Code = $p.ExitCode; Out = $ms.ToArray(); Text = $text.ToString(); Err = $err.Result }
}
function Omap([string]$cmd, [byte[]]$in = $null) { Remote "$script:On$cmd" $in }
function OutText($r) { [Text.Encoding]::UTF8.GetString($r.Out).Trim() }

function Send([string]$local, [string]$path, [switch]$NoCheck) {  # sent, read back, compared
  $b = [IO.File]::ReadAllBytes($local)
  $put = Omap "/bin/ksh -c 'cat > $path'" $b
  if ($put.Code -ne 0) { Fail "$(Split-Path -Leaf $local) 보내기 실패: $($put.Err.Trim())" }
  if ($NoCheck) { return }
  $back = Omap "/bin/cat $path"
  if ($back.Code -ne 0 -or -not [Linq.Enumerable]::SequenceEqual([byte[]]$back.Out, [byte[]]$b)) { Fail "보낸 $(Split-Path -Leaf $local)가 원본과 다릅니다" }
}
function SendAll([string[]]$locals) {  # to the stage; read back in one login (each login takes seconds), one by one only if that differs
  $n = 0
  $paths = foreach ($f in $locals) { "$Stage/$(Split-Path -Leaf $f)" }
  foreach ($f in $locals) {
    $n++
    Write-Host -NoNewline ("`r  보내는 중 {0}/{1}  {2,-30}" -f $n, $locals.Count, (Split-Path -Leaf $f))
    Send $f @($paths)[$n - 1] -NoCheck
  }
  Write-Host ''
  Write-Host '  비교하는 중 (보낸 파일을 다시 읽음)'
  $all = New-Object IO.MemoryStream
  foreach ($f in $locals) { $b = [IO.File]::ReadAllBytes($f); $all.Write($b, 0, $b.Length) }
  $back = Omap "/bin/cat $($paths -join ' ')"
  if ($back.Code -eq 0 -and [Linq.Enumerable]::SequenceEqual([byte[]]$back.Out, [byte[]]$all.ToArray())) { return }
  Note '다르게 도착한 파일이 있어 하나씩 다시 보냅니다'
  for ($i = 0; $i -lt $locals.Count; $i++) { Send $locals[$i] @($paths)[$i] }
}
function FetchTree([string]$dir, [string]$local) {  # a folder of the head unit's into a local folder; each file checked by its size
  $walk = 'walk() { for f in "$1"/*; do if [ -d "$f" ] && [ ! -L "$f" ]; then echo "D 0 $f"; walk "$f"; elif [ -f "$f" ]; then echo "F $(wc -c < "$f") $f"; fi; done; }; walk '
  $ls = Omap "/bin/ksh -c '$walk$dir'"
  if ($ls.Code -ne 0) { return $false }
  New-Item -ItemType Directory -Force $local | Out-Null
  foreach ($line in ((OutText $ls) -split "`n")) {
    if ($line -notmatch '^(D|F) +(\d+) (.+)$') { continue }
    $kind, $size, $path = $Matches[1], [long]$Matches[2], $Matches[3]
    $lp = Join-Path $local ($path.Substring($dir.Length + 1) -replace '/', '\')
    if ($kind -eq 'D') { New-Item -ItemType Directory -Force $lp | Out-Null; continue }
    $f = Omap "/bin/cat $path"
    if ($f.Code -ne 0 -or $f.Out.Length -ne $size) { Note "$path 복사본 크기가 다릅니다"; return $false }
    [IO.File]::WriteAllBytes($lp, $f.Out)
  }
  $true
}
function FetchFile([string]$path, [string]$local) {
  $f = Omap "/bin/cat $path"
  if ($f.Code -ne 0) { return $false }
  New-Item -ItemType Directory -Force (Split-Path -Parent $local) | Out-Null
  [IO.File]::WriteAllBytes($local, $f.Out)
  $true
}
function Kind([string]$p) { OutText (Omap "/bin/ksh -c 'if [ -L $p ]; then echo link; elif [ -d $p ]; then echo dir; elif [ -f $p ]; then echo file; else echo absent; fi'") }

$script:Node = ''
function Reach([string[]]$list) {  # those with ssh open, tried at the same time
  $c = @($list | Where-Object { $_ } | ForEach-Object { $t = New-Object Net.Sockets.TcpClient; @{ H = $_; C = $t; T = $t.ConnectAsync($_, 22) } })
  if ($c) { try { [void][Threading.Tasks.Task]::WaitAll([Threading.Tasks.Task[]]@($c | ForEach-Object { $_.T }), 4000) } catch {} }
  foreach ($x in $c) { if ($x.C.Connected) { $x.H }; $x.C.Close() }
}
function Connect {
  $script:Node = ''
  Step '헤드유닛 연결'
  if ($env:NHA_HOST) { $hosts = @($env:NHA_HOST) }
  else {
    $hosts = @(Reach '169.254.199.99', '169.254.199.119')
    if (-not $hosts) {  # another address: whatever answers on the cable
      Write-Host '  다른 주소를 찾는 중'
      [void](ping.exe -n 2 -w 500 169.254.255.255)
      $hosts = @(Reach @(Get-NetNeighbor -AddressFamily IPv4 -ErrorAction SilentlyContinue | Where-Object { $_.IPAddress -like '169.254.*' -and $_.IPAddress -ne '169.254.255.255' -and $_.LinkLayerAddress -notmatch '^(00-?){6}$' } | ForEach-Object { $_.IPAddress } | Select-Object -Unique))
    }
    if (-not $hosts) { $script:Lost = $true; Fail '헤드유닛에 연결되지 않습니다.' }
  }
  if (-not $script:Ask) { $script:Ask = AskFile }
  if (-not $script:Pw -and (Test-Path $Login)) { $script:Pw = [Text.Encoding]::ASCII.GetString([byte[]]@([Convert]::FromBase64String((Get-Content -Raw $Login).Trim()) | ForEach-Object { $_ -bxor 0x5a })) }
  foreach ($h in $hosts) {
    $script:Host_ = $h
    $r = Remote 'uname -n'
    if ($r.Code -ne 0 -and $r.Err -match 'Permission denied') {
      if ($r.Err -match 'ssh_askpass') { $script:Ask = ''; Fail $NoAsk }
      Note '이 헤드유닛은 공장 기본 비밀번호를 받지 않습니다. 전에 코딩이나 개조를 맡긴 곳에 root 비밀번호를 물어보고 입력하세요. 입력해도 글자가 보이지 않는 것이 정상입니다.'
      $s = Read-Host '헤드유닛 root 비밀번호' -AsSecureString
      $script:Pw = [Runtime.InteropServices.Marshal]::PtrToStringAuto([Runtime.InteropServices.Marshal]::SecureStringToBSTR($s))
      $r = Remote 'uname -n'
    }
    if ($r.Code -eq 0 -and (OutText $r) -match '^hu-') { break }
  }
  if ($r.Code -ne 0 -and $r.Err -match 'Permission denied') { $script:Pw = ''; Fail '비밀번호가 맞지 않습니다. 참고: iDrive 6이라도 EntryNav2 헤드유닛에는 설치할 수 없습니다.' }
  if ($r.Code -ne 0) { Fail "헤드유닛이 응답하지 않습니다: $($r.Err.Trim())" }
  $node = OutText $r
  if ($node -match '^hu-omap') { $script:On = '' }
  elseif ($node -match '^hu-jacinto') { $script:On = 'on -f hu-omap ' }
  else { Fail "NBT EVO 헤드유닛이 아닙니다(이름 $node). 이 프로그램은 iDrive 6(NBT EVO)용입니다." }
  $script:Node = $node
  Ok "$node 연결됨 ($script:Host_)"
}

# ---- what this head unit has now, for the menu (read only)
$PkgLine = if (Test-Path (Join-Path $Pkg 'nexthud-aa.version')) { (Get-Content -TotalCount 1 (Join-Path $Pkg 'nexthud-aa.version')).Split(',')[0].Trim() } else { '' }
$script:Nbt = @{ Tag = ''; Dir = ''; Why = '' }  # nbt-aad's release on this computer (Get-NbtHere)
$script:SendNbt = $false
function Probe {
  $script:Nbt = Get-NbtHere
  $sh = @'
P=@R@/var/opt/hmi/data/rw/Plugins/CarPlayMenu
if [ -f $P/libnexthud-aa.so ]; then v=; read -r v < $P/nexthud-aa.version; echo plugin=ours; echo "ver=$v"
elif [ -e "$P" ]; then echo plugin=other
else echo plugin=none; fi
grep -q 'CarPlayMenu boot hook' @R@/bin/start_screen.sh 2>/dev/null && echo cpa=1
N=@R@/opt/aa/nbt-aad
[ -f @R@/var/opt/nbtapp/apps/com.github.sq00ky.android-auto/nbt-aad ] && N=@R@/var/opt/nbtapp/apps/com.github.sq00ky.android-auto/nbt-aad
case $N in */nbtapp/*) k=app ;; *) k=hand ;; esac
if [ -f $N ]; then echo nbt=$k; else echo nbt=none; fi
[ -f $N ] && ls -l $N | { read -r a b c d n r; echo "nbtsize=$n"; }
[ -f @R@/var/opt/hmi/data/rw/carplaymenu/nexthud_off ] && echo off=1
grep -q '^# nexthud-aa: ' ${N%/nbt-aad}/nbt-aad.env @R@/var/opt/nbtapp/data/com.github.sq00ky.android-auto/nbt-aad.env 2>/dev/null && echo left=1
grep -q 'NEXTHUD-AA boot hook' @R@/bin/start_screen.sh 2>/dev/null && echo left=1
exit 0
'@
  $r = Omap '/bin/ksh' ([Text.Encoding]::ASCII.GetBytes((($sh -replace '@R@', $R) -replace "`r", '')))
  if ($r.Code -ne 0 -or (OutText $r) -notmatch '(?m)^plugin=') { $script:Node = ''; Fail "헤드유닛 상태를 읽지 못했습니다(설치 여부를 알 수 없음). Enter를 눌러 다시 시도하세요. $("$($r.Err)".Trim())" }
  $s = @{ plugin = 'none'; nbtsize = ''; ver = ''; cpa = ''; nbt = ''; nbtcur = ''; off = ''; left = '' }
  foreach ($l in ((OutText $r) -split "`n")) { if ($l -match '^(\w+)=(.*)$') { $s[$Matches[1]] = $Matches[2].Trim() } }
  $s.ver = $s.ver.Split(',')[0].Trim()
  $f = if ($script:Nbt.Dir) { Join-Path $script:Nbt.Dir 'nbt-aad' }  # the release's own file: the same size = that version
  if ($f -and $s.nbtsize -and (Test-Path $f) -and "$((Get-Item $f).Length)" -eq $s.nbtsize) { $s.nbtcur = '1' }
  $s
}
function Other($s) { $s.plugin -eq 'other' -or ($s.cpa -and $s.plugin -ne 'ours') }
function Show($s) {
  Write-Host ''
  Write-Host '  이 차의 지금 상태' -ForegroundColor White
  switch ($s.plugin) {
    'ours' { Ok "$($s.ver) 설치됨, HUD $(if ($s.off) { '꺼짐(안드로이드 오토의 원래 화살표)' } else { '켜짐(NEXTHUD)' })" }
    default { Write-Host "  [ ] NEXTHUD-AA 설치 안 됨$(if (Other $s) { ' (CarPlay용 HUD 프로그램 있음: 설치하면 바뀌고, 제거하면 되돌아옴)' })" }
  }
  if ($s.left -and $s.plugin -ne 'ours') { Note '예전에 설치한 NEXTHUD-AA의 설정이 남아 있어 안드로이드 오토 길안내가 HUD에 나오지 않습니다. [5] 제거로 지우세요(지금 있는 HUD 프로그램은 그대로 둠).' }
  switch ($s.nbt) {
    'none' { Write-Host "  [ ] nbt-aad(안드로이드 오토) 없음$(if ($script:Nbt.Dir) { ": $($script:Nbt.Tag)을 함께 설치합니다" } else { ": '01_Prepare.cmd'로 받아 두면 함께 설치합니다" })" }
    '' { }
    default { Ok "nbt-aad(안드로이드 오토) 있음$(if ($s.nbtcur) { " ($($script:Nbt.Tag))" } elseif ($script:Nbt.Tag) { ". 노트북에 받아 둔 $($script:Nbt.Tag)과 다름: $(if ($s.nbt -eq 'app') { '휴대폰의 NbtApps 앱에서 업데이트할 수 있음' } else { '[1]에서 함께 바꿀 수 있음' })" })" }
  }
  Write-Host "  이 설치 파일: $PkgLine"
}
function InstallLabel($s) {
  if ($s.plugin -ne 'ours') { return '처음 설치' }
  if ($s.ver -eq $PkgLine) { return "다시 설치 (같은 버전, $($s.ver -replace '^nexthud-aa ', ''))" }
  "업데이트 ($($s.ver -replace '^nexthud-aa ', '') → $($PkgLine -replace '^nexthud-aa ', ''))"
}
function Confirm-Install($s) {
  Write-Host ''
  $script:SendNbt = $s.nbt -eq 'none' -and [bool]$script:Nbt.Dir
  Write-Host "  $(InstallLabel $s): 헤드유닛에서 바뀌는 것" -ForegroundColor White
  Write-Host '   - 플러그인 폴더: NEXTHUD 그림, iDrive의 NEXTHUD 메뉴, 안드로이드 오토 길안내를 읽는 프로그램'
  Write-Host '   - /bin/start_screen.sh: 시동 때 위 프로그램을 켜는 한 줄'
  if ($script:SendNbt) {
    Write-Host "   - nbt-aad(안드로이드 오토) $($script:Nbt.Tag): 공식 파일 그대로 /opt/aa 와 iDrive 메뉴에 설치, HUD에 필요한 'Show navigation' 켬"
    if ($script:Nbt.Tag -ne $NbtTested) { Write-Host "     (NEXTHUD-AA와 함께 확인한 버전은 $NbtTested 입니다)" }
  } elseif ($s.nbt -eq 'none') {
    Note "차에 nbt-aad가 없고, 노트북에 받아 둔 것도 없습니다. 인터넷이 될 때 '01_Prepare.cmd'를 먼저 실행하면 함께 설치합니다."
    Write-Host '      지금 계속하면 NEXTHUD-AA만 설치합니다. nbt-aad는 나중에 [1]로 넣을 수 있습니다.'
  } else { Write-Host '  바뀌지 않는 것: 이미 있는 nbt-aad 프로그램과 그 메뉴 설정, 계기판 표시' }
  Write-Host '   - nbt-aad.env: 길안내가 NEXTHUD를 거쳐 가게 하는 두 줄(NEXTHUD를 끄면 원래 화살표가 나오고, 제거하면 줄도 빠짐)'
  if (Other $s) { Write-Host '   - 있던 CarPlay용 HUD 프로그램: 보관하고 바꿉니다. [5] 제거를 하면 되돌아옵니다.' }
  Write-Host '  원래 파일은 이 PC(backups 폴더)와 헤드유닛 두 곳에 남습니다. 도중에 실패하면 그 자리에서 되돌립니다.'
  if ($s.plugin -eq 'ours') { Write-Host '  iDrive 메뉴 설정과 HUD 켜짐·꺼짐은 그대로 유지됩니다.' }
  else { Write-Host '  처음 설치는 HUD를 꺼 둔 채 끝납니다. 재시작 뒤 [2] 상태가 정상이면 [3]으로 켭니다.' }
  if ((Read-Host '  계속할까요? (y/n)') -ne 'y') { return $false }
  if ($s.nbt -eq 'hand' -and $script:Nbt.Dir -and -not $s.nbtcur) {
    Write-Host "  노트북에 받아 둔 nbt-aad $($script:Nbt.Tag)이 차의 것과 다릅니다. 함께 바꾸면 지금 파일은 헤드유닛에 남겨 둡니다."
    $script:SendNbt = (Read-Host '  바꾸려면 y, 그대로 두려면 Enter') -eq 'y'
  }
  $true
}
function Confirm-Uninstall {
  Write-Host ''
  Write-Host '  제거: 플러그인 폴더를 헤드유닛의 백업 폴더로 옮기고, start_screen.sh의 한 줄과 nbt-aad.env의 두 줄을 뺍니다.' -ForegroundColor White
  Write-Host '  헤드유닛을 재시작하면 안드로이드 오토(nbt-aad)의 원래 HUD 화살표로 돌아갑니다. nbt-aad는 그대로입니다.'
  (Read-Host '  계속할까요? (y/n)') -eq 'y'
}
function Hint([string]$t) {  # unit.sh's refusals, in Korean
  $h = @(
    @('stale lock', '다른 설치가 아직 진행 중입니다. 1분 뒤 다시 실행하세요.'),
    @('Cannot copy', '헤드유닛에 파일을 쓰지 못했습니다(빈 공간 부족일 수 있음). 바뀐 것은 없습니다. [6] 진단 저장 파일을 보내 주세요.'),
    @('Cannot remount', '헤드유닛의 시동 파일 자리를 쓰기 가능으로 바꾸지 못했습니다. 바뀐 것은 없습니다. 헤드유닛을 재시작하고 다시 해 보세요.'),
    @('.nexthud-aa.probe', '헤드유닛의 시동 파일 자리에 쓰지 못했습니다(공간 부족일 수 있음). 바뀐 것은 없습니다.'),
    @('The package is incomplete', '전송된 파일이 빠졌습니다. 바뀐 것은 없습니다. 다시 실행하세요.'),
    @('is damaged and no original', '시동 파일이 손상됐고 헤드유닛에 원본이 없습니다. 재시작하지 말고, 노트북 backups 폴더의 start_screen.sh를 지우지 마세요.'),
    @('ROLLBACK INCOMPLETE', '되돌리기가 끝나지 않았습니다. 헤드유닛을 재시작하지 말고, 위의 백업 폴더 경로를 적어 도움을 청하세요.'),
    @('NEXTHUD-AA is not installed', 'NEXTHUD-AA가 설치되어 있지 않습니다.'))
  foreach ($p in $h) { if ($t.Contains($p[0])) { Note $p[1]; return } }
  Note '위의 ERROR 줄이 이유입니다. 그 줄을 그대로 알려 주시면 도와드릴 수 있습니다.'
}
function Mark([bool]$good, [string]$ok, [string]$bad) { if ($good) { Ok $ok } else { Note $bad } }
function Summary([string]$t) {  # unit.sh status, in Korean
  Write-Host ''
  Write-Host '  요약' -ForegroundColor White
  Mark ($t -match 'plugin: installed') 'NEXTHUD-AA 설치됨' 'NEXTHUD-AA 설치 안 됨'
  Mark ($t -match 'nbt-aad: /') 'nbt-aad 있음' 'nbt-aad가 없음'
  Mark ($t -match 'turn arrows \(nbt-aad menu\): on') "nbt-aad 'Show navigation in HUD/gauge cluster' 체크됨" "Android Auto > Settings > Cluster & HUD에서 'Show navigation in HUD/gauge cluster'를 체크하세요"
  if ($t -match 'nbt-aad: /') { Mark ($t -match 'nbt-aad.env: route guidance through NEXTHUD-AA') 'nbt-aad의 길안내가 NEXTHUD를 거쳐 감' 'nbt-aad의 길안내가 NEXTHUD를 거치지 않아 HUD를 서로 차지합니다. [1]로 다시 설치하고 헤드유닛을 재시작하세요' }
  Mark ($t -match 'cluster map profile \(nbt-aad menu\): Off') '지도 프로필 Off (정상)' 'Android Auto > Settings > Cluster & HUD > Cluster map profile을 Off로 바꾸세요'
  Mark ($t -match 'adapter: running') '길안내 읽는 프로그램 동작 중' '길안내 읽는 프로그램이 멈춰 있습니다(설치 직후면 헤드유닛을 재시작하세요)'
  Mark ($t -match 'NEXTHUD: running') 'NEXTHUD 동작 중' 'NEXTHUD가 멈춰 있습니다(설치 직후면 헤드유닛을 재시작하세요)'
  if ($t -match 'iDrive apps: there') { Ok '코딩 되어 있음(iDrive가 메뉴를 불러옴)' }
  elseif ($t -match 'iDrive apps: missing') {
    Note '코딩 필요: 재시작한 뒤 iDrive가 메뉴를 불러오지 않았습니다. 재시작한 지 2분이 안 됐으면 잠시 뒤 다시 보세요.'
    Write-Host '      헤드유닛 3000 HMI에서 REMOTE_HMI를 aktiv로 (A4A, A4A_REMOTE_APPS, TOUCH_COMMAND 중 하나여도 됨). 방법은 안내서 1장'
  } else { Note '코딩 여부는 아직 모름: 설치하고 헤드유닛을 재시작한 뒤 다시 보세요' }
  Mark ($t -match 'car file .*: there') 'iDrive 메뉴의 차량 정보 있음' '차량 정보 없음: iDrive가 메뉴를 불러온 뒤에 나옵니다'
  Mark ($t -match '(?m)^\s*have=1') '지금 길안내를 읽고 있음' '읽은 길안내 없음: 안드로이드 오토에서 경로 안내를 시작한 뒤 다시 보세요'
  if ($t -match 'NEXTHUD switch: off') { Note 'HUD 꺼짐(안드로이드 오토의 원래 화살표): 위가 모두 정상이면 [3] HUD 켜기' } else { Ok 'HUD 켜짐(NEXTHUD)' }
}

function Run([string]$act) {
  $names = @{ install = '설치'; uninstall = '제거'; status = '상태'; 'hud-on' = 'HUD 켜기'; 'hud-off' = 'HUD 끄기'; restore = '시동 파일 되돌리기' }
  $change = $act -in 'install', 'uninstall'
  Ui-Open "NEXTHUD-AA $($PkgLine -replace '^nexthud-aa ', '')   $($names[$act])" @(
    if ($act -eq 'install') { '설치 파일' }
    if (-not $script:Node) { '헤드유닛 연결' }
    '헤드유닛으로 보내기'
    if ($change) { '바뀔 수 있는 파일을 이 컴퓨터에 먼저 복사' }
    $names[$act]
    if ($change) { '마무리' })
  $files = @()
  if ((Get-Content -Raw $Unit) -match "(?m)^FILES='(.*)'$") { $files = $Matches[1] -split ' ' | Where-Object { $_ } }
  if (-not $files) { Fail 'tools\unit.sh의 파일 목록을 읽지 못했습니다.' }
  if ($act -eq 'install') {
    Step '설치 파일'
    foreach ($f in $files) { if (-not (Test-Path (Join-Path $Pkg $f))) { Fail "설치 파일에 $($f)가 없습니다." } }
    Ok (Get-Content -Raw (Join-Path $Pkg 'nexthud-aa.version')).Trim()
  }
  if (-not $script:Node) { Connect }
  $first = $act -eq 'install' -and (Kind "$R$Plugin/libnexthud-aa.so") -eq 'absent'
  if ($act -eq 'install' -and $Action) { $st = Probe; $script:SendNbt = $st.nbt -eq 'none' -and [bool]$script:Nbt.Dir }  # the menu has asked already
  $nbt = @(if ($act -eq 'install' -and $script:SendNbt) { Get-ChildItem -File $script:Nbt.Dir | ForEach-Object { $_.FullName } })

  Step '헤드유닛으로 보내기'
  if ((Omap "/bin/ksh -c 'rm -rf $Stage; mkdir -p $Stage'").Code -ne 0) { Fail "헤드유닛에 $($Stage)를 만들지 못했습니다." }
  SendAll @(@($Unit) + @(if ($act -eq 'install') { $files | ForEach-Object { Join-Path $Pkg $_ } } else { Join-Path $Pkg 'nbt-env.sh' }) + $nbt)
  Ok '보내고 비교함'

  $stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
  if ($change) {
    Step '바뀔 수 있는 파일을 이 컴퓨터에 먼저 복사'
    $pre = Join-Path $Backups "$stamp-$act-before"
    New-Item -ItemType Directory -Force $pre | Out-Null
    $man = @()
    foreach ($p in @('/bin/start_screen.sh', '/opt/aa/nbt-aad.env', '/var/opt/nbtapp/data/com.github.sq00ky.android-auto/nbt-aad.env', $Plugin)) {
      $k = Kind "$R$p"
      $lp = Join-Path $pre ($p.TrimStart('/') -replace '/', '\')
      if ($k -eq 'file') { if (-not (FetchFile "$R$p" $lp)) { Note "$p 는 이 컴퓨터로 복사하지 못했습니다(헤드유닛에는 백업됩니다)" }; $man += "file    $p" }
      elseif ($k -eq 'dir') { if (-not (FetchTree "$R$p" $lp)) { Note "$p 는 이 컴퓨터로 복사하지 못했습니다(헤드유닛에는 백업됩니다)" }; $man += "folder  $p" }
      else { $man += "$k  $p" }
    }
    [IO.File]::WriteAllLines((Join-Path $pre 'manifest.txt'), [string[]]$man)
    Ok $pre
  }

  Step $names[$act]
  $u = Remote "$script:On/bin/ksh $Stage/unit.sh $act$(if ($act -eq 'install') { " --stage $Stage$(if ($nbt) { " --nbt $Stage" })" })" -Live
  if ($u.Code -eq 255) { Fail "헤드유닛과 연결이 끊겼습니다. $("$($u.Err)".Trim())`n      차 안에서는 작업이 이어지거나 되돌려집니다. 헤드유닛을 재시작하지 말고, 1분 뒤에 다시 연결해 상태를 보세요." }
  if ($change -and $u.Code -eq 0) { Step '마무리' }
  $off = $first -and $u.Code -eq 0 -and (Omap "/bin/ksh $Stage/unit.sh hud-off").Code -eq 0  # the first install: HUD off (step 1)
  [void](Omap "/bin/ksh -c 'rm -rf $Stage'")
  if ($u.Text -match '(?m)^NEXTHUD-AA [a-z]*; backup: (.+)$') {
    $ub = $Matches[1].Trim()
    $dst = Join-Path $Backups "$stamp-$act-unit"
    if (FetchTree "$R$ub" $dst) { Ok "헤드유닛 백업을 이 컴퓨터에도 복사: $dst" } else { Note "헤드유닛 백업은 헤드유닛에만 있습니다: $ub" }
  }
  if ($u.Code -ne 0) {
    if ($Ui.On) { Ui-Close bad; Write-Host ''; ($u.Text -split "`r?`n") -match '^(ERROR|ROLLBACK)' | ForEach-Object { Write-Host "    $_" } }  # they may have run out of the box
    if ("$($u.Err)".Trim()) { Write-Host "    $($u.Err.Trim())" }  # ssh's or ksh's own words
    Write-Host ''; Hint $u.Text; Fail "$act 실패(위 줄에 무엇을 되돌렸는지 나옵니다)."
  }
  Ui-Close
  if ($act -eq 'status') { Summary $u.Text }
  Write-Host ''
  if ($off) { Ok 'HUD는 꺼 둠(처음 설치): 상태가 정상이면 메뉴 [3]으로 켭니다' }
  switch ($act) {
    'install' {
      Ok '설치 완료. 헤드유닛을 재시작해야 적용됩니다.'
      if ($nbt -and $st.nbt -ne 'hand') {
        Write-Host '  재시작한 뒤 안드로이드 오토 처음 연결:'
        Write-Host '   1. iDrive의 미디어/라디오에서 Android Auto를 열고 시작을 누릅니다.'
        Write-Host '   2. 휴대폰 블루투스를 차와 새로 연결합니다(이미 있으면 지우고 다시). iDrive의 휴대폰 설정에서 오디오는 켜고 앱(Apps)은 끕니다.'
      }
      Write-Host '  안드로이드 오토로 경로 안내를 켠 뒤 [2] 상태를 보세요.'
    }
    'restore' { Ok '시동 파일을 확인했습니다. 헤드유닛을 재시작해야 적용됩니다.' }
    'uninstall' { Ok '제거 완료. 헤드유닛을 재시작하면 원래대로 돌아갑니다(nbt-aad는 그대로).' }
  }
}

function Restart {  # in one login: BMW's own planned restart, as nbt-aad's "Restart iDrive" (idrive-reboot.md there: the tool does not find its libraries by itself); HMI 1703 has it on hu-jacinto only. Failed, or still up after 25 s: libcpreboot.so, as NEXTHUD's installer
  Ui-Open "NEXTHUD-AA   헤드유닛 재시작" @(if (-not $script:Node) { '헤드유닛 연결' }; '헤드유닛 재시작')
  if (-not $script:Node) { Connect }
  Step '헤드유닛 재시작'
  Write-Host '  재시작을 시키는 중 (최대 1분 30초). 차 화면이 꺼지면 된 것입니다.'
  $sh = @(
    'S=@S@; mkdir -p $S; rm -f $S/no; cat > $S/libcpreboot.so; echo restart=begin'
    'L=/opt/car/lib:/opt/core/lib:/opt/sys/lib:/opt/os/lib:/boot/lib:/lib:/usr/lib'
    '( for f in @R@/opt/car/bin/OnOffDSICommander @R@/opt/core/bin/OnOffDSICommander; do [ -f $f ] && LD_LIBRARY_PATH=$L $f ecureset && exit 0; done'
    '[ -f @R@/net/hu-jacinto/opt/car/bin/OnOffDSICommander ] && LD_LIBRARY_PATH=$L on -f hu-jacinto /opt/car/bin/OnOffDSICommander ecureset && exit 0'
    'echo 1 > $S/no ) & i=0'
    'while [ $i -lt 25 ] && [ ! -f $S/no ]; do sleep 1; i=$((i + 1)); done'
    'LD_PRELOAD=$S/libcpreboot.so /bin/cat < /dev/null; echo restart=failed; rm -rf $S') -join '; '
  $r = RemoteOnce "$script:On/bin/ksh -c '$($sh -replace '@R@', $R -replace '@S@', $Stage)'" ([IO.File]::ReadAllBytes((Join-Path $Pkg 'libcpreboot.so'))) -Max 75  # once: it goes down before it answers
  $script:Node = ''
  $t = OutText $r
  if ($t -notmatch 'restart=begin') { $script:Lost = $true; Fail '헤드유닛과 연결이 끊겨 재시작을 시키지 못했습니다.' }
  if ($t -match 'restart=failed') { Fail "헤드유닛이 재시작하지 않았습니다. 볼륨 버튼을 약 30초 누르세요. $("$($r.Err)".Trim())" }
  Ui-Close
  Write-Host ''
  Ok '헤드유닛이 재시작합니다. 화면이 다시 나올 때까지 1~2분 기다리세요.'
  Write-Host '  2분이 지나도 화면이 그대로면 볼륨 버튼을 약 30초 누르세요.'
  Write-Host '  재시작하면 SSH가 꺼집니다. 상태를 보려면 Bavarian으로 SSH를 다시 켜세요(노트북에 인터넷 필요).'
}
function Ask-Restart {  # $true: it restarts
  if ((Read-Host '  차를 세워 둔 상태에서 지금 헤드유닛을 재시작할까요? (y/n)') -eq 'y') { return (Once 'restart') }
  Write-Host '  나중에 메뉴 [7]이나 볼륨 버튼 약 30초로 재시작하세요.'
  $false
}
function Net-Help {  # what it nearly always is when the head unit is not reached
  Note '가장 흔한 까닭:'
  Write-Host '      1. SSH가 꺼졌거나 ENET 케이블이 빠짐 (꽂은 뒤 1분쯤 걸리고, 헤드유닛을 재시작하면 SSH가 꺼짐)'
  Write-Host '         -> 차 전원과 케이블을 확인하고, Bavarian에서 Enable SSH를 다시 누르세요.'
  Write-Host '      2. 휴대폰 인터넷이 끊김 (SSH를 켤 때 필요)'
  Write-Host '         -> 휴대폰 핫스팟이나 USB 테더링이 연결되어 있는지 확인하세요.'
}
function Stopped($e) {
  Ui-Close bad
  Write-Host ''; Write-Host "  [X] $($e.Exception.Message)" -ForegroundColor Red
  if ($script:Lost) { $script:Node = ''; Net-Help }
}

function Hide([string[]]$lines, [switch]$Log) {  # no Bluetooth / Wi-Fi addresses, no VIN, not the login; from the car's logs no line about a passphrase
  foreach ($l in $lines) {
    if ($Log -and $l -match '(?i)pass|psk|wpa|ssid|secret|token') { continue }
    if ($script:Pw) { $l = $l.Replace($script:Pw, '***') }
    $l = $l -replace '(?i)(\b(?:lat|lon|latitude|longitude|altitude)\b["\\]*\s*[=:]\s*["\\]*)-?[\d.]+', '$1(위치 가림)'
    ($l -replace '(?i)\b[0-9a-f]{2}([:-][0-9a-f]{2}){5}\b', '(주소 가림)') -replace '\b[A-HJ-NPR-Z0-9]{17}\b', '(차대번호 가림)'
  }
}
function Diag {  # [6]: this computer, the head unit and its logs in one file on the desktop; changes nothing in the car
  Ui-Open 'NEXTHUD-AA   진단 저장' @('진단 저장', '파일로 저장')
  Step '진단 저장'
  $o = New-Object Collections.Generic.List[string]
  $add = { param($title, $lines) $o.Add(''); $o.Add("##### $title"); foreach ($l in @($lines)) { $o.Add("$l") } }
  $o.Add("NEXTHUD-AA 진단 $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')  설치 파일: $PkgLine")
  & $add '노트북' @([Environment]::OSVersion.VersionString, "ssh $(Get-Command ssh.exe -ErrorAction SilentlyContinue | ForEach-Object { (Get-Item $_.Source).VersionInfo.ProductVersion })")
  & $add '랜' (Get-NetAdapter -ErrorAction SilentlyContinue | ForEach-Object { "$($_.Name) | $($_.InterfaceDescription) | $($_.Status)" })
  & $add '169.254 주소' (Get-NetIPAddress -AddressFamily IPv4 -ErrorAction SilentlyContinue | Where-Object { $_.IPAddress -like '169.254.*' } | ForEach-Object { "$($_.InterfaceAlias) $($_.IPAddress) $($_.AddressState)" })
  try {
    if (-not $script:Node) { Connect }
    & $add '연결' "$script:Node ($script:Host_)"
    if ((Omap "/bin/ksh -c 'mkdir -p $Stage'").Code -eq 0) {
      Send $Unit "$Stage/unit.sh"
      $d = Omap "/bin/ksh $Stage/unit.sh diag"
      & $add '헤드유닛' (Hide ((OutText $d) -split "`r?`n") -Log)
      if ("$($d.Err)".Trim()) { & $add '헤드유닛 오류' $d.Err.Trim() }
      [void](Omap "/bin/ksh -c 'rm -rf $Stage'")
    }
    foreach ($f in 'nexthud-aa.log', 'nexthud.log', 'carplaymenu.log', 'nexthud.state', 'nbt-aad.log') {
      Write-Host "  $f 읽는 중"
      $c = Omap "/bin/cat $R/dev/shmem/$f"
      $l = @(if ($c.Code -eq 0) { Hide ((OutText $c) -split "`r?`n") -Log } else { '(없음)' })
      if ($f -eq 'nbt-aad.log' -and $c.Code -eq 0) { $l = @($l | Where-Object { $_ -match 'Build:|\[(Kombi\w*|AA cluster|HudTerm|kombi-player|Feature|Status)\]' }) }  # the rest is not ours to copy
      if ($l.Count -gt 800) { $l = $l[0..99] + "... ($($l.Count - 800)줄 줄임)" + $l[-700..-1] }
      & $add $f $l
    }
  } catch [Stop] { Ui-Mark warn; & $add '연결 실패' (Hide $_.Exception.Message) }
  Step '파일로 저장'
  Get-ChildItem "$Backups\log-*.txt" -ErrorAction SilentlyContinue | Sort-Object LastWriteTime | Select-Object -Last 3 | ForEach-Object {
    & $add "설치 창의 기록 $($_.Name)" (Hide (Get-Content -Encoding UTF8 $_.FullName | Where-Object { $_ -notmatch '^(Username|RunAs User|Machine|Host Application|사용자 이름|RunAs 사용자|컴퓨터|호스트 응용 프로그램)' }))
  }
  $dir = if ($env:NHA_LOCAL_BACKUPS) { $env:NHA_LOCAL_BACKUPS } else { [Environment]::GetFolderPath('Desktop') }
  $file = Join-Path $dir "NEXTHUD-AA 진단 $(Get-Date -Format 'MMdd-HHmmss').txt"
  [IO.File]::WriteAllLines($file, $o, (New-Object Text.UTF8Encoding $true))
  Ui-Close
  Write-Host ''
  Ok "저장함: $file"
  Write-Host '  이 파일 하나를 보내 주세요. Wi-Fi 비밀번호, 블루투스 주소, 차대번호, 차 위치(좌표)는 뺐습니다. 도로 이름은 들어 있을 수 있습니다.'
}
function Confirm-Restore {
  Write-Host ''
  Write-Host '  비상 복구: 재시작 뒤 화면이 안 나오거나 이상할 때 씁니다.' -ForegroundColor White
  Write-Host '  시동 파일(/bin/start_screen.sh)에서 NEXTHUD-AA가 넣은 한 줄만 뺍니다. 다른 것은 바꾸지 않습니다.'
  Write-Host '  먼저 Bavarian 프로그램으로 SSH를 켜 두세요.'
  (Read-Host '  계속할까요? (y/n)') -eq 'y'
}
function Once([string]$act) {
  $script:Lost = $false
  try { if ($act -eq 'diag') { Diag } elseif ($act -eq 'restart') { Restart } else { Run $act }; return $true }
  catch [Stop] { Stopped $_; return $false }
}

function Header {
  Write-Host ''
  Write-Host "NEXTHUD-AA  $($PkgLine -replace '^nexthud-aa ', '')" -ForegroundColor White
  Write-Host '  BMW G30 순정 HUD에 안드로이드 오토 길안내(회전 화살표, 차로, 거리)를 NEXTHUD 그림으로 띄웁니다.'
  Write-Host '  필요: iDrive 6(NBT EVO), ENET 케이블 연결, 헤드유닛 SSH 켜짐(Bavarian 프로그램)'
  Write-Host "  안드로이드 오토(nbt-aad)가 없으면 '01_Prepare.cmd'로 받아 둔 것을 함께 설치합니다."
  Write-Host '  주소와 비밀번호는 자동입니다. 자세한 안내: docs\install-ko.md'
}
try {
  try { New-Item -ItemType Directory -Force $Backups | Out-Null; $Ui.File = "$Backups\log-$(Get-Date -Format 'yyyyMMdd-HHmmss')-$PID.txt"; [void](Start-Transcript -Path $Ui.File) } catch {}  # for [6]
  if ($Action -eq 'restore' -and -not (Confirm-Restore)) { exit 0 }
  if ($Action) {
    if (-not (Once $Action)) { exit 1 }
    if ($Action -eq 'restore') { [void](Ask-Restart) }
    exit 0
  }
  Ui-Splash
  while ($true) {
    Ui-Clear
    if (-not $st -or (Ui-Can)) { Header }
    $st = $null; $script:Lost = $false
    try { Connect; $st = Probe; Show $st }
    catch [Stop] { Stopped $_ }
    if (-not $st) {
      Write-Host ''
      $c = Read-Host 'Enter: 다시 시도 / 6: 진단 저장 / 0: 끝'
      if ($c -eq '0') { break }
      if ($c -eq '6') { [void](Once 'diag'); [void](Read-Host 'Enter를 누르면 다시 시도합니다') }
      continue
    }
    $ours = $st.plugin -eq 'ours'; $gone = $ours -or $st.left  # $gone: something of ours to take out
    Write-Host ''
    Write-Host "  [1] $(InstallLabel $st)"
    Write-Host '  [2] 상태 보기 (아무것도 바꾸지 않음)'
    if ($ours) { Write-Host '  [3] HUD 켜기   [4] HUD 끄기   [5] 제거' } elseif ($gone) { Write-Host '  [5] 제거' }
    Write-Host '  [6] 진단 저장 (아무것도 바꾸지 않음, 문제가 있을 때 보낼 파일을 바탕화면에 만듦)'
    Write-Host '  [7] 헤드유닛 재시작'
    Write-Host '  [0] 끝'
    $c = Read-Host '번호'
    if ($c -eq '0') { break }
    $act = @{ '1' = 'install'; '2' = 'status'; '3' = 'hud-on'; '4' = 'hud-off'; '5' = 'uninstall'; '6' = 'diag'; '7' = 'restart' }[$c]
    if (-not $act -or ($act -in 'hud-on', 'hud-off' -and -not $ours) -or ($act -eq 'uninstall' -and -not $gone)) { continue }
    if ($act -eq 'install' -and -not (Confirm-Install $st)) { continue }
    if ($act -eq 'uninstall' -and -not (Confirm-Uninstall)) { continue }
    if ($act -eq 'restart') { if ((Read-Host '  차를 세워 둔 상태에서 헤드유닛을 재시작할까요? (y/n)') -ne 'y') { continue } }
    $done = Once $act
    if (-not $done) { Note '[6] 진단 저장으로 만든 파일을 보내 주시면 원인을 찾을 수 있습니다.' }
    if ($done -and ($act -eq 'restart' -or ($act -in 'install', 'uninstall' -and (Ask-Restart)))) {
      if ((Read-Host 'SSH를 다시 켠 뒤 Enter를 누르면 상태를 볼 수 있습니다 (0: 끝)') -eq '0') { break }
      continue
    }
    [void](Read-Host 'Enter를 누르면 메뉴로 돌아갑니다')
  }
} finally {
  Ui-Close bad
  try { [void](Stop-Transcript) } catch {}
  if ($script:Ask -like '*-askpass-*' -and (Test-Path $script:Ask)) { Remove-Item -Force $script:Ask -ErrorAction SilentlyContinue }
}
