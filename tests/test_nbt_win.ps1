# tools/nbt.ps1 (nbt-aad's release fetched on the computer) against a made-up releases page on this computer: a right download, a
# file that is not the published one, no internet with and without an earlier download. Only prepare.ps1 (at home) fetches, and only
# when the car has none; install.ps1 (in the car) takes what is here.
#   powershell -NoProfile -ExecutionPolicy Bypass -File tests\test_nbt_win.ps1
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.Encoding]::UTF8
$T = Join-Path $env:TEMP "nha-nbt-$PID"; $web = "$T\web"; $port = 20000 + $PID % 20000
New-Item -ItemType Directory -Force "$web\Releases" | Out-Null
$env:NHA_NBT = "$T\have"; $env:NHA_NBT_API = "http://localhost:$port/latest"
. (Join-Path (Split-Path -Parent $PSScriptRoot) 'tools\nbt.ps1')
foreach ($f in $NbtFiles) { [IO.File]::WriteAllText("$web\Releases\$f", "made-up $f") }
Compress-Archive "$web\Releases" "$web\Releases.zip"
[IO.File]::WriteAllText("$web\nbt-aad", 'made-up nbt-aad'); [IO.File]::WriteAllText("$web\kombi-player", 'made-up kombi-player')
function Page([string]$tag, [string]$bad) {
  $a = foreach ($f in 'nbt-aad', 'kombi-player', 'Releases.zip') {
    $h = if ($f -eq $bad) { '0' * 64 } else { (Get-FileHash "$web\$f").Hash.ToLower() }
    @{ name = $f; digest = "sha256:$h"; browser_download_url = "http://localhost:$port/$f" }
  }
  [IO.File]::WriteAllText("$web\latest", (@{ tag_name = $tag; assets = @($a) } | ConvertTo-Json -Depth 5))
}
$fails = 0
function Check([string]$what, [bool]$c) { if ($c) { Write-Host "  ok: $what" } else { Write-Host "  FAILED: $what"; $script:fails++ } }
$job = Start-Job -ArgumentList $web, $port {
  param($web, $port)
  $l = New-Object Net.HttpListener; $l.Prefixes.Add("http://localhost:$port/"); $l.Start()
  while ($true) {
    $c = $l.GetContext(); $n = $c.Request.Url.AbsolutePath.TrimStart('/')
    if ($n -eq 'quit') { $c.Response.Close(); break }  # Stop-Job alone waits minutes for GetContext
    if ($n -eq 'latest') { $c.Response.ContentType = 'application/json' }
    $b = [IO.File]::ReadAllBytes("$web\$n"); $c.Response.OutputStream.Write($b, 0, $b.Length); $c.Response.Close()
  }
}
try {
  $env:NHA_NBT_API = 'http://localhost:9/latest'
  $n = Get-Nbt; Check 'no internet, nothing here: none, with the reason' (-not $n.Dir -and $n.Why)
  $env:NHA_NBT_API = "http://localhost:$port/latest"
  Page 'v1.9.9' ''
  for ($i = 0; $i -lt 20; $i++) { try { [void](Invoke-WebRequest -UseBasicParsing $env:NHA_NBT_API); break } catch { Start-Sleep -Milliseconds 500 } }
  $n = Get-Nbt; Check 'fetched: seven files, as published' ($n.Tag -eq 'v1.9.9' -and @(Get-ChildItem $n.Dir).Count -eq 7 -and (Get-Content -Raw "$($n.Dir)\libNbtAad.so") -eq 'made-up libNbtAad.so' -and -not $n.Why)
  Page 'v1.10.0' 'kombi-player'
  $n = Get-Nbt; Check 'a file that is not the published one: not used, the earlier version stays' ($n.Tag -eq 'v1.9.9' -and $n.Why -match 'kombi-player' -and -not (Test-Path "$T\have\v1.10.0"))
  Page 'v1.10.0' ''
  $n = Get-Nbt; Check 'the next try is right' ($n.Tag -eq 'v1.10.0')
  Page 'v1.11.0' ''
  $n = Get-NbtHere; Check 'in the car: what is here, GitHub not asked' ($n.Tag -eq 'v1.10.0' -and $n.Dir -and -not (Test-Path "$T\have\v1.11.0"))
  $repo = Split-Path -Parent $PSScriptRoot
  Check 'install.ps1 fetches nothing' ((Get-Content -Raw "$repo\tools\install.ps1") -notmatch 'Get-Nbt\b|Invoke-(WebRequest|RestMethod)')
  $env:NHA_DESKTOP = "$T\desk"; New-Item -ItemType Directory -Force $env:NHA_DESKTOP | Out-Null
  function Prepare([string]$answer) {  # its answer from a file, as in test_install_win.ps1
    [IO.File]::WriteAllText("$T\keys", "$answer`r`n")
    cmd.exe /c "powershell.exe -NoProfile -ExecutionPolicy Bypass -File $repo\tools\prepare.ps1 < $T\keys 2>&1" | Out-String
  }
  $o = Prepare 'y'; Check 'at home, the car has Android Auto: not fetched' ($o -match '이미 있나요' -and -not (Test-Path "$T\have\v1.11.0") -and (Test-Path "$T\desk\BMW 2*.lnk"))
  $o = Prepare ''; Check 'at home, none or not known: fetched' ((Test-Path "$T\have\v1.11.0\nbt-aad") -and $o -match 'v1\.11\.0 받아 둠')
  Remove-Item -Recurse "$T\have\v1.11.0"
  $env:NHA_NBT_API = 'http://localhost:9/latest'
  $n = Get-Nbt; Check 'no internet: the newest one here (1.10 after 1.9)' ($n.Tag -eq 'v1.10.0' -and $n.Dir)
} finally { try { [void](Invoke-WebRequest -UseBasicParsing -TimeoutSec 5 "http://localhost:$port/quit") } catch {}; Stop-Job $job; Remove-Job -Force $job; Remove-Item -Recurse -Force $T -ErrorAction SilentlyContinue }
if ($fails) { Write-Host "test_nbt_win: $fails failed"; exit 1 }
Write-Host 'test_nbt_win: OK'
