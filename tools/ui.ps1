# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# The fixed screen of install.ps1 and prepare.ps1: the steps stand still at the top, the log runs in a box of $Ui.Rows lines, what
# to do next comes below. Between Ui-Open and Ui-Close every Write-Host goes to the box, so the callers keep their own lines.
# Not a console, or a small window (also the tests): the lines one after another, as without this file.
$Ui = @{ On = $false; Rows = 7; Title = ''; Steps = @(); At = -1; Log = @(); Top = 0; W = 0; File = '' }  # File: the transcript to go on with
function Ui-Can {
  try { $Host.Name -eq 'ConsoleHost' -and -not [Console]::IsOutputRedirected -and -not [Console]::IsInputRedirected -and [Console]::WindowHeight -ge 24 -and [Console]::WindowWidth -ge 72 -and -not $env:NHA_PLAIN } catch { $false }
}
function Ui-Clear { if (Ui-Can) { Clear-Host } }
function Ui-Splash {  # 3.5 seconds of tools/splash.txt (tools/splash.py) as the installer opens; a key ends it. Nothing where it cannot be drawn
  $f = Join-Path $PSScriptRoot 'splash.txt'
  if (-not (Ui-Can) -or [Console]::WindowWidth -lt 119 -or [Console]::WindowHeight -lt 29 -or -not (Test-Path $f)) { return }
  try {
    Clear-Host
    [Console]::CursorVisible = $false
    [Console]::Write("$([char]27)[0m"); $esc = [Console]::CursorLeft    # not 0: the colours would come out as letters
    [Console]::Write([char]0x2580); $wide = [Console]::CursorLeft       # 2: a font that draws the block two cells wide
    if ($esc -eq 0 -and $wide -eq 1) {
      Clear-Host
      $end = 0; $t = [Diagnostics.Stopwatch]::StartNew(); $ms = 700, 250, 2550
      foreach ($pic in [IO.File]::ReadAllText($f) -split "`f") {
        [Console]::SetCursorPosition(0, 1)
        [Console]::Write($pic)
        $end += $ms[0]; $ms = $ms[1..2]
        while ($t.ElapsedMilliseconds -lt $end -and -not [Console]::KeyAvailable) { Start-Sleep -Milliseconds 30 }
        if ([Console]::KeyAvailable) { break }
      }
      while ([Console]::KeyAvailable) { [void][Console]::ReadKey($true) }
    }
  } catch {} finally { try { [Console]::ResetColor(); [Console]::CursorVisible = $true; Clear-Host } catch {} }
}
function Ui-Fit([string]$s, [int]$w) {  # exactly $w cells: Korean letters take two
  $b = New-Object Text.StringBuilder; $n = 0
  foreach ($c in ($s -replace '[\x00-\x1f\x7f]', ' ').ToCharArray()) {
    $x = if ([int]$c -ge 0x1100 -and ([int]$c -le 0x115f -or ([int]$c -ge 0x2e80 -and [int]$c -le 0xd7a3) -or ([int]$c -ge 0xf900 -and [int]$c -le 0xfaff) -or ([int]$c -ge 0xff00 -and [int]$c -le 0xff60))) { 2 } else { 1 }
    if ($n + $x -gt $w) { break }
    [void]$b.Append($c); $n += $x
  }
  $b.ToString() + ' ' * ($w - $n)
}
function Ui-Row([int]$y, [string]$s, [string]$color) {
  [Console]::SetCursorPosition(0, $Ui.Top + $y)
  [Console]::ForegroundColor = $color
  [Console]::Write((Ui-Fit $s $Ui.W))
  [Console]::ResetColor()
}
function Ui-Draw {
  $m = @{ wait = '[    ]', 'DarkGray'; run = '[ .. ]', 'Cyan'; ok = '[ OK ]', 'Green'; warn = '[ !! ]', 'Yellow'; bad = '[멈춤]', 'Red' }
  $line = '-' * $Ui.W; $y = 0
  Ui-Row ($y++) $Ui.Title White
  Ui-Row ($y++) $line DarkGray
  foreach ($s in $Ui.Steps) { Ui-Row ($y++) "  $($m[$s.State][0])  $($s.Name)" $m[$s.State][1] }
  Ui-Row ($y++) $line DarkGray
  $from = [Math]::Max(0, $Ui.Log.Count - $Ui.Rows)
  for ($i = 0; $i -lt $Ui.Rows; $i++) { $l = $Ui.Log[$from + $i]; if ($l) { Ui-Row ($y++) "  $($l[0])" $l[1] } else { Ui-Row ($y++) '' Gray } }
  Ui-Row ($y++) $line DarkGray
  [Console]::SetCursorPosition(0, $Ui.Top + $y)
}
function Ui-Open([string]$title, [string[]]$steps) {
  if (-not (Ui-Can)) { return }
  $Ui.Title = "  $title"; $Ui.At = -1; $Ui.Log = @(); $Ui.W = [Math]::Min(78, [Console]::WindowWidth - 1)
  $Ui.Steps = @($steps | ForEach-Object { @{ Name = $_; State = 'wait' } })
  if ($Ui.File) { try { [void](Stop-Transcript) } catch {} }  # it does not see what is drawn: the lines are added to its file here
  Clear-Host
  $Ui.Top = [Console]::CursorTop; $Ui.On = $true
  [Console]::CursorVisible = $false
  Ui-Draw
}
function Ui-Line([string]$s, [string]$color = 'Gray') {
  $s = $s.Trim()
  if (-not $s) { return }
  if ($Ui.File) { try { [IO.File]::AppendAllText($Ui.File, "  $s`r`n") } catch {} }
  $Ui.Log += , @($s, $color)
  Ui-Draw
}
function Ui-Mark([string]$state) { if ($Ui.On -and $Ui.At -ge 0) { $Ui.Steps[$Ui.At].State = $state } }
function Ui-Close([string]$state = 'ok') {  # the screen stays; from here on lines are printed below it
  if (-not $Ui.On) { return }
  if ($Ui.At -ge 0 -and $Ui.Steps[$Ui.At].State -eq 'run') { Ui-Mark $state }
  Ui-Draw
  $Ui.On = $false
  [Console]::CursorVisible = $true
  if ($Ui.File) { try { [void](Start-Transcript -Append -Path $Ui.File) } catch {} }
}
function Step($t) {
  if (-not $Ui.On) { Write-Host ''; Write-Host "==> $t" -ForegroundColor White; return }
  if ($Ui.At -ge 0 -and $Ui.Steps[$Ui.At].State -eq 'run') { Ui-Mark ok }
  $Ui.At = @($Ui.Steps | ForEach-Object { $_.Name }).IndexOf($t)
  if ($Ui.At -lt 0) { Clear-Host; $Ui.Steps += @{ Name = $t }; $Ui.At = $Ui.Steps.Count - 1 }
  Ui-Mark run
  Ui-Line "==> $t" White
}
function Ok($t) { Write-Host "  [OK] $t" -ForegroundColor Green }
function Note($t) { Write-Host "  [!] $t" -ForegroundColor Yellow }
function Write-Host([Parameter(Position = 0)]$Object = '', [switch]$NoNewline, [ConsoleColor]$ForegroundColor) {
  if ($Ui.On) { Ui-Line "$Object" $(if ($PSBoundParameters.ContainsKey('ForegroundColor')) { $ForegroundColor } else { 'Gray' }) }
  else { Microsoft.PowerShell.Utility\Write-Host @PSBoundParameters }
}
function Read-Host {  # a password asked for while the screen stands (Connect)
  if (-not $Ui.On) { return Microsoft.PowerShell.Utility\Read-Host @args }
  [Console]::CursorVisible = $true
  $x = Microsoft.PowerShell.Utility\Read-Host @args
  [Console]::CursorVisible = $false
  Ui-Row ($Ui.Steps.Count + $Ui.Rows + 4) '' Gray
  $x
}
