# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# nbt-aad's latest stable release from its own releases page, unmodified (not part of this package): fetched by prepare.ps1 at
# home (Get-Nbt); install.ps1 in the car only takes what is here (Get-NbtHere): a slow phone connection took ten minutes there. Each file is compared with the SHA-256 GitHub
# gives for it; the folder nbt-aad\<version> appears only when all is right. No internet: the newest one already here.
# Tests: NHA_NBT (a folder instead of nbt-aad), NHA_NBT_API (an address instead of GitHub's).
$NbtDir = if ($env:NHA_NBT) { $env:NHA_NBT } else { Join-Path (Split-Path -Parent $PSScriptRoot) 'nbt-aad' }
$NbtFiles = 'NbtAad.manifest', 'NbtAad.xml', 'NbtAad_ALL_Texts.zip', 'NbtAad_ALL_Images.zip', 'libNbtAad.so'
$NbtTested = 'v1.9.133'
function Get-NbtHere {  # the newest one on this computer, as Get-Nbt gives it; no internet used
  $have = Get-ChildItem -Directory $NbtDir -ErrorAction SilentlyContinue | Where-Object { $_.Name -match '^v\d+(\.\d+)+$' } | Sort-Object { [version]$_.Name.Substring(1) } | Select-Object -Last 1
  if ($have) { @{ Tag = $have.Name; Dir = $have.FullName; Why = '' } } else { @{ Tag = ''; Dir = ''; Why = '' } }
}
function Get-Nbt {  # @{ Tag; Dir; Why } (Dir '' = none; Why = what kept it from asking GitHub)
  $why = ''
  $ProgressPreference = 'SilentlyContinue'  # its bar makes a download many times slower
  try {
    [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
    $api = if ($env:NHA_NBT_API) { $env:NHA_NBT_API } else { 'https://api.github.com/repos/Sq00ky/Supra-iDrive6-Android-Auto/releases/latest' }  # latest: no pre-releases
    $rel = Invoke-RestMethod -UseBasicParsing -TimeoutSec 15 $api
    $tag = "$($rel.tag_name)"
    if ($tag -notmatch '^v\d+(\.\d+)+$') { throw "이름이 이상한 버전: $tag" }
    $dir = Join-Path $NbtDir $tag
    if (-not (Test-Path $dir)) {
      Write-Host "  nbt-aad $tag 내려받는 중 (공식 배포처, 약 2MB. 인터넷이 느리면 몇 분 걸립니다)"
      $part = "$dir.part"
      Remove-Item -Recurse -Force $part -ErrorAction SilentlyContinue
      New-Item -ItemType Directory -Force $part | Out-Null
      foreach ($f in 'nbt-aad', 'kombi-player', 'Releases.zip') {
        $a = $rel.assets | Where-Object { $_.name -eq $f }
        if (-not $a) { if ($f -eq 'kombi-player') { continue }; throw "배포 파일에 $f 없음" }
        Write-Host "  받는 중: $f"
        Invoke-WebRequest -UseBasicParsing -TimeoutSec 120 $a.browser_download_url -OutFile (Join-Path $part $f)
        if ("$($a.digest)" -ne "sha256:$((Get-FileHash -Algorithm SHA256 (Join-Path $part $f)).Hash.ToLower())") { throw "$f 이 공식 파일과 다름" }
      }
      Add-Type -AssemblyName System.IO.Compression.FileSystem
      $z = [IO.Compression.ZipFile]::OpenRead((Join-Path $part 'Releases.zip'))
      try {
        foreach ($f in $NbtFiles) {
          $e = $z.Entries | Where-Object { $_.Name -eq $f } | Select-Object -First 1
          if (-not $e) { throw "Releases.zip에 $f 없음" }
          [IO.Compression.ZipFileExtensions]::ExtractToFile($e, (Join-Path $part $f))
        }
      } finally { $z.Dispose() }
      Remove-Item (Join-Path $part 'Releases.zip')
      Move-Item $part $dir
    }
    return @{ Tag = $tag; Dir = $dir; Why = '' }
  } catch { $why = "$($_.Exception.Message)" }
  $n = Get-NbtHere
  $n.Why = $why
  $n
}
