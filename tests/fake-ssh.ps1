# tests/test_install_win.ps1: a stand-in for ssh.exe (tools/install.ps1 NHA_SSH). The options and the host are skipped; the command
# runs in WSL on a made-up head unit (tests/fake-remote.sh), its stdin and stdout passed through as they are (binary).
$cmd = $null; $hostSeen = $false
for ($i = 0; $i -lt $args.Count; $i++) {
  $a = [string]$args[$i]
  if ($a -eq '-o') { $i++; continue }
  if ($a.StartsWith('-')) { continue }
  if (-not $hostSeen) { $hostSeen = $true; continue }
  $cmd = $a
}
if ($args -notcontains 'MACs=+hmac-sha1') { [Console]::Error.WriteLine('no matching MAC found. Their offer: hmac-sha1'); exit 255 }  # as the head unit's old sshd
if ($env:NHA_DENY -and $cmd -match $env:NHA_DENY) { [Console]::Error.WriteLine('Permission denied (publickey,password).'); exit 255 }
if ($env:NHA_CUT -and $cmd -match $env:NHA_CUT) { [Console]::Error.WriteLine('Connection reset by peer'); exit 255 }
if ($env:NHA_DROP -and $cmd -notmatch 'unit\.sh (install|hud)') {  # every n-th login lost (not unit.sh's run)
  $cf = "$env:NHA_LOCAL_BACKUPS-drops"; $n = 1 + [int](Get-Content $cf -ErrorAction SilentlyContinue); Set-Content $cf $n
  if ($n % [int]$env:NHA_DROP -eq 0) { [Console]::Error.WriteLine('Connection reset by peer'); exit 255 }
}
$env:NHA_CMD = $cmd
$env:WSLENV = 'NHA_CMD/u:NHA_ROOT/u:NHA_STAGE/u:NHA_SSH_LOG/u:NHA_TBIN/u'
$psi = New-Object Diagnostics.ProcessStartInfo
$psi.FileName = 'wsl.exe'
$w = '/mnt/' + $PSScriptRoot.Substring(0, 1).ToLower() + ($PSScriptRoot.Substring(2) -replace '\\', '/')  # D:\x -> /mnt/d/x
$psi.Arguments = "-d Ubuntu-22.04 -u root -- bash $w/fake-remote.sh"
$psi.UseShellExecute = $false
$p = [Diagnostics.Process]::Start($psi)
$p.WaitForExit()
exit $p.ExitCode
