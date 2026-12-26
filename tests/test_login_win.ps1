# tools/install.ps1 AskFile: does the login reach Windows' own OpenSSH, wherever the zip was unpacked and whatever the user is called?
# A key locked with a made-up password stands in for the head unit: ssh-keygen.exe asks for it the way ssh.exe does (SSH_ASKPASS).
#   powershell -NoProfile -ExecutionPolicy Bypass -File tests\test_login_win.ps1
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.Encoding]::UTF8
$repo = Split-Path -Parent $PSScriptRoot
$gen = "$env:windir\System32\OpenSSH\ssh-keygen.exe"  # not the one of Git, which reads Korean paths
$T = "$env:SystemDrive\Users\Public\nha-login-$PID"
$pw = 'a&b!c%d^e'
$fails = 0
function Check([string]$what, [bool]$c) { if ($c) { Write-Host "  ok: $what" } else { Write-Host "  FAILED: $what"; $script:fails++ } }
$ast = [Management.Automation.Language.Parser]::ParseFile("$repo\tools\install.ps1", [ref]$null, [ref]$null)
$fn = ($ast.FindAll({ param($n) $n -is [Management.Automation.Language.FunctionDefinitionAst] -and $n.Name -in 'AskFile' }, $true) | ForEach-Object { $_.Extent.Text }) -join "`n"
function Find([string]$dir, [hashtable]$set) {  # AskFile as in a zip unpacked at $dir, for a user with these folders
  New-Item -ItemType Directory -Force "$dir\tools" | Out-Null
  Copy-Item "$repo\tools\askpass.cmd" "$dir\tools"
  [IO.File]::WriteAllText("$dir\tools\find.ps1", "[Console]::OutputEncoding = [Text.Encoding]::UTF8`nfunction Fail(`$t) { 'none'; exit }`n$fn`nAskFile", (New-Object Text.UTF8Encoding $true))
  $keep = @{}
  foreach ($k in $set.Keys) { $keep[$k] = [Environment]::GetEnvironmentVariable($k); [Environment]::SetEnvironmentVariable($k, $set[$k]) }
  try { "$(powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$dir\tools\find.ps1")".Trim() }
  finally { foreach ($k in $keep.Keys) { [Environment]::SetEnvironmentVariable($k, $keep[$k]) } }
}
function Opens([string]$ask) {
  $psi = New-Object Diagnostics.ProcessStartInfo
  $psi.FileName = $gen; $psi.Arguments = "-y -f $T\key"
  $psi.UseShellExecute = $false; $psi.CreateNoWindow = $true
  $psi.RedirectStandardInput = $true; $psi.RedirectStandardOutput = $true; $psi.RedirectStandardError = $true
  $e = $psi.EnvironmentVariables; $e['SSH_ASKPASS'] = $ask; $e['SSH_ASKPASS_REQUIRE'] = 'force'; $e['DISPLAY'] = 'x'; $e['NHA_PW'] = $pw
  $p = [Diagnostics.Process]::Start($psi); $p.StandardInput.Close()
  $err = $p.StandardError.ReadToEndAsync(); $out = $p.StandardOutput.ReadToEnd(); $p.WaitForExit()
  $p.ExitCode -eq 0 -and $out -match '^ssh-'
}
try {
  New-Item -ItemType Directory $T | Out-Null
  & $gen -q -t rsa -b 2048 -N $pw -f "$T\key"
  $ko = "$T\홍길동"; New-Item -ItemType Directory $ko | Out-Null
  $f = Find "$T\bmw" @{ TEMP = $ko }
  Check 'unpacked in C:\bmw: the file in the zip itself, no copy' ($f -eq "$T\bmw\tools\askpass.cmd" -and (Opens $f))
  Check '(the test sees it: from a Korean path the login does not arrive)' (-not (Opens "$ko\askpass.cmd") -and -not (Opens (Copy-Item "$repo\tools\askpass.cmd" $ko -PassThru).FullName))
  $f = Find "$ko\바탕 화면" @{ TEMP = $ko }
  Check 'a Korean user name, unpacked on the desktop: a copy in the public folder' ($f -like "$env:PUBLIC\nexthud-aa-askpass-*.cmd" -and (Opens $f)); Remove-Item $f
  $f = Find "$ko\바탕 화면" @{ TEMP = $ko; PUBLIC = "$T\none" }
  Check 'the public folder closed: ProgramData' ($f -like "$env:ProgramData\nexthud-aa-askpass-*.cmd" -and (Opens $f)); Remove-Item $f
  $f = Find "$T\a b (1)" @{ TEMP = $T }
  Check 'a folder with spaces and brackets: a copy in TEMP' ($f -like "$T\nexthud-aa-askpass-*.cmd" -and (Opens $f))
  Check 'nowhere to put it: said, no password asked' ((Find "$ko\바탕 화면" @{ TEMP = $ko; PUBLIC = "$T\none"; ProgramData = "$T\none" }) -eq 'none')
} finally { Remove-Item -Recurse -Force $T -ErrorAction SilentlyContinue }
if ($fails) { Write-Host "test_login_win: $fails failed"; exit 1 }
Write-Host 'test_login_win: OK'
