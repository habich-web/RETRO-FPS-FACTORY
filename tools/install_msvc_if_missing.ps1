param([string]$ProjectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path $ProjectRoot).Path
$log = Join-Path $root 'msvc_install_diagnostics_v09493.txt'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$component = 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64'
$workload = 'Microsoft.VisualStudio.Workload.VCTools'
$installerUrl = 'https://aka.ms/vs/17/release/vs_BuildTools.exe'
$installer = Join-Path $env:TEMP 'RFF_vs_BuildTools_2022.exe'
function Note([string]$s) { ('[{0}] {1}' -f (Get-Date -Format o),$s) | Tee-Object -FilePath $log -Append }
function Installed {
  if (-not (Test-Path -LiteralPath $vswhere)) { return $false }
  $found = & $vswhere -latest -products '*' -requires $component -property installationPath 2>$null | Select-Object -First 1
  return [bool]$found
}
function SignatureOK([string]$file) {
  $sig = Get-AuthenticodeSignature -LiteralPath $file
  if ($sig.Status -ne 'Valid' -or -not $sig.SignerCertificate) { return $false }
  $cert = $sig.SignerCertificate
  # Require a valid Microsoft-issued Authenticode signer; do not accept an arbitrary signed installer.
  return ($cert.Subject -match '(^|,\s*)O=Microsoft Corporation(,|$)')
}
Set-Content -LiteralPath $log -Value 'RETRO FPS FACTORY v0.9.49.3 - MSVC INSTALL DIAGNOSTICS'
try {
  if (Installed) { Note 'Already installed: MSVC C++ toolchain; skipping installation.'; exit 0 }
  if (-not [Environment]::Is64BitOperatingSystem) { throw '64-bit Windows required.' }
  Note 'MSVC C++ toolchain missing. Downloading only the official Microsoft bootstrapper.'
  Write-Host 'Microsoft Visual Studio 2022 Build Tools C++ workload is missing.'
  Write-Host 'Installation can require several GB, administrator approval, and a restart.'
  $answer = Read-Host 'Download and install Microsoft Build Tools now? Type YES to approve'
  if ($answer -cne 'YES') { Note 'Installation declined by user.'; exit 3 }
  $ProgressPreference = 'SilentlyContinue'
  Invoke-WebRequest -Uri $installerUrl -OutFile $installer -MaximumRedirection 5 -UseBasicParsing
  if (-not (SignatureOK $installer)) { throw 'Installer Authenticode verification failed: not a valid Microsoft Corporation signature.' }
  $hash = (Get-FileHash -LiteralPath $installer -Algorithm SHA256).Hash
  Note ('Microsoft installer verified. SHA256: {0}' -f $hash)
  Note ('Installer URL: {0}' -f $installerUrl)
  Note 'Requesting Windows UAC administrator approval for installation.'
  $arguments = @('--quiet','--wait','--norestart','--add',$workload,'--includeRecommended')
  # --includeRecommended covers the Windows SDK and CMake integration in the C++ workload.
  # Start-Process -Verb RunAs requests elevation through Windows; user may decline.
  $proc = Start-Process -FilePath $installer -ArgumentList $arguments -Verb RunAs -PassThru -Wait
  Note ('Microsoft installer exit code: {0}' -f $proc.ExitCode)
  if ($proc.ExitCode -eq 3010 -or $proc.ExitCode -eq 1641) { throw 'Microsoft installer requests a restart. Restart Windows and rerun BUILD_ONLY.bat.' }
  if ($proc.ExitCode -ne 0) { throw ('Microsoft installer failed with exit code {0}. See Visual Studio installer logs in TEMP.' -f $proc.ExitCode) }
  if (-not (Installed)) { throw 'Installer exited successfully but the required MSVC component is not detectable. Check Visual Studio Installer, then rerun BUILD_ONLY.bat.' }
  Note 'MSVC C++ toolchain installed and detected. Returning to build.'
  exit 0
} catch {
  Note ('STOPPED: {0}' -f $_.Exception.Message)
  Note 'Do not disable antivirus or restore quarantined files.'
  exit 1
} finally {
  # Delete downloaded installer after verification/use; no installer executable is bundled with the game.
  if (Test-Path -LiteralPath $installer) { Remove-Item -LiteralPath $installer -Force -ErrorAction SilentlyContinue }
}
