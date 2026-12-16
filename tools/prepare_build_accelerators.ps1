param([Parameter(Mandatory=$true)][string]$SharedRoot)
$ErrorActionPreference = 'Stop'
$toolsDir = Join-Path $SharedRoot 'accelerators'
New-Item -ItemType Directory -Force -Path $toolsDir | Out-Null
function Install-VerifiedGitHubAsset([string]$repo,[string]$tag,[string]$assetName,[string]$binaryName,[string]$folder) {
  $targetDir = Join-Path $toolsDir $folder
  $target = Join-Path $targetDir $binaryName
  if (Test-Path $target) { try { & $target --version 2>$null | Out-Null; if ($LASTEXITCODE -eq 0) { return $target } } catch {} }
  try {
    $release = Invoke-RestMethod -Uri "https://api.github.com/repos/$repo/releases/tags/$tag" -Headers @{ 'User-Agent'='RetroFPSFactory' } -TimeoutSec 30
    $asset = @($release.assets | Where-Object { $_.name -eq $assetName }) | Select-Object -First 1
    if (-not $asset -or -not $asset.digest -or $asset.digest -notmatch '^sha256:([a-fA-F0-9]{64})$') { throw 'GitHub did not publish a SHA256 digest for this archive' }
    $expected = $Matches[1]
    $archive = Join-Path $env:TEMP ([guid]::NewGuid().ToString() + '.zip')
    $staging = Join-Path $env:TEMP ('rff_accel_' + [guid]::NewGuid().ToString('N'))
    try {
      Invoke-WebRequest -Uri $asset.browser_download_url -OutFile $archive -TimeoutSec 180
      $actual = (Get-FileHash -Algorithm SHA256 -Path $archive).Hash
      if ($actual -ine $expected) { throw 'Archive SHA256 verification failed' }
      New-Item -ItemType Directory -Force -Path $staging | Out-Null
      Expand-Archive -LiteralPath $archive -DestinationPath $staging -Force
      $exe = Get-ChildItem -LiteralPath $staging -Recurse -File -Filter $binaryName | Select-Object -First 1
      if (-not $exe) { throw "Archive does not contain $binaryName" }
      New-Item -ItemType Directory -Force -Path $targetDir | Out-Null
      Copy-Item -LiteralPath $exe.FullName -Destination $target -Force
      & $target --version 2>$null | Out-Null
      if ($LASTEXITCODE -ne 0) { throw "$binaryName failed its version check" }
      return $target
    } finally { Remove-Item -LiteralPath $archive,$staging -Recurse -Force -ErrorAction SilentlyContinue }
  } catch { Write-Warning "Optional accelerator $binaryName unavailable: $($_.Exception.Message)"; return $null }
}
$ninja = Install-VerifiedGitHubAsset 'ninja-build/ninja' 'v1.13.1' 'ninja-win.zip' 'ninja.exe' 'ninja-1.13.1'
$sccache = Install-VerifiedGitHubAsset 'mozilla/sccache' 'v0.12.0' 'sccache-v0.12.0-x86_64-pc-windows-msvc.zip' 'sccache.exe' 'sccache-0.12.0'
if ($ninja) { Write-Output "RFF_NINJA=$ninja" }
if ($sccache) { Write-Output "RFF_SCCACHE=$sccache" }
