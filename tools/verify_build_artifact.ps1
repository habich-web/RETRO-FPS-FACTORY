param(
  [string]$ProjectRoot = (Join-Path $PSScriptRoot '..'),
  [int]$BuildExitCode = -1,
  [switch]$VerifyBeforeLaunch
)
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath($ProjectRoot)
$exe = Join-Path $root 'dist\RetroFPS\retro_fps.exe'
$report = Join-Path $root 'launch_integrity_diagnostics_v09492.txt'
$manifest = Join-Path $root 'dist\RetroFPS\build_artifact_sha256.txt'
$lines = New-Object System.Collections.Generic.List[string]
$lines.Add('RETRO FPS FACTORY v0.9.49.2 - Build artifact diagnostics')
$lines.Add('UTC: ' + [DateTime]::UtcNow.ToString('o'))
$lines.Add('Build exit code: ' + $BuildExitCode)
$lines.Add('Artifact: ' + $exe)
$lines.Add('Launch requested: ' + [bool]$VerifyBeforeLaunch)
$lines.Add('This report is NOT a malware scan or safety certification.')
$lines.Add('Antivirus protections must remain enabled. Do not restore quarantined files without assessment.')
$ok = $true
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) {
  $lines.Add('STATUS: MISSING - possibly failed build or antivirus quarantine')
  $lines.Add('ACTION: Review antivirus protection history and build_log.txt. Do not add exclusions.')
  $ok = $false
} else {
  try {
    $file = Get-Item -LiteralPath $exe -ErrorAction Stop
    $hash = (Get-FileHash -LiteralPath $exe -Algorithm SHA256 -ErrorAction Stop).Hash
    $lines.Add('STATUS: PRESENT')
    $lines.Add('Size bytes: ' + $file.Length)
    $lines.Add('SHA256: ' + $hash)
    if ($VerifyBeforeLaunch) {
      if (!(Test-Path -LiteralPath $manifest)) {
        $lines.Add('ERROR: Missing build hash manifest; refusing launch.')
        $ok = $false
      } else {
        $expected = (Get-Content -LiteralPath $manifest -Raw).Trim()
        if ($expected -cne $hash) {
          $lines.Add('ERROR: Artifact differs from last recorded build hash; refusing launch.')
          $ok = $false
        } else {
          $lines.Add('SHA256 matches last recorded build artifact (integrity only, not malware safety).')
        }
      }
    } elseif ($BuildExitCode -eq 0) {
      Set-Content -LiteralPath $manifest -Value $hash -Encoding ASCII
      $lines.Add('SHA256 manifest written for later integrity check.')
    }
  } catch {
    $lines.Add('ERROR: Cannot inspect executable: ' + $_.Exception.Message)
    $lines.Add('ACTION: Antivirus may be blocking file access; check protection history.')
    $ok = $false
  }
}
$lines.Add('Compiler and dependencies: see build_log.txt (MSVC only; SDL3 fetched from pinned upstream release tag).')
$lines | Set-Content -LiteralPath $report -Encoding UTF8
$lines | ForEach-Object { Write-Output $_ }
if (!$ok) { exit 3 }
exit 0
