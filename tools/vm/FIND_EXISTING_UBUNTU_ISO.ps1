# Resolve an existing, verified ISO without downloading a second copy.
# Prefer the DVD medium already attached to the registered VirtualBox VM.
param([string]$VmName = 'RetroFPS-Agent33-Isolated', [switch]$Quiet)
$ErrorActionPreference = 'Stop'
$vbox = Join-Path ${env:ProgramFiles} 'Oracle\VirtualBox\VBoxManage.exe'
if (-not (Test-Path -LiteralPath $vbox)) { throw 'VirtualBox not installed.' }
$vmRegistered = @(& $vbox list vms 2>&1) | Where-Object { [string]$_ -match ('^"' + [regex]::Escape($VmName) + '"\s+\{') }
$info = @()
if ($vmRegistered) { $info = @(& $vbox showvminfo $VmName --machinereadable 2>&1) }
$isoCandidates = New-Object 'System.Collections.Generic.List[string]'
foreach ($line in $info) {
  $s = [string]$line
  # VBoxManage machinereadable: SATA-1-0="C:\...\ubuntu-...iso" (DVD)
  if ($s -match '^\S+-\d+-\d+="([^"]+\.iso)"$') { $isoCandidates.Add($Matches[1]) }
}
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$isoCandidates.Add((Join-Path $env:LOCALAPPDATA 'RetroFPSFactory\AgentVM\ubuntu_iso\ubuntu-26.04.1-live-server-amd64.iso'))
$isoCandidates.Add((Join-Path $root 'tools\cache\agent33_vm\ubuntu_iso\ubuntu-26.04.1-live-server-amd64.iso'))
# Upgrades extracted beside older releases can find their previous cache.
$parent = Split-Path -Parent $root
foreach ($folder in @(Get-ChildItem -LiteralPath $parent -Directory -ErrorAction SilentlyContinue)) {
  $isoCandidates.Add((Join-Path $folder.FullName 'tools\cache\agent33_vm\ubuntu_iso\ubuntu-26.04.1-live-server-amd64.iso'))
}
$releaseBase = 'https://releases.ubuntu.com/26.04.1/'
$checksums = Join-Path $root 'tools\cache\agent33_vm\ubuntu_iso\SHA256SUMS'
if (-not (Test-Path -LiteralPath $checksums)) {
  New-Item -ItemType Directory -Force -Path (Split-Path -Parent $checksums) | Out-Null
  Invoke-WebRequest -Uri ($releaseBase + 'SHA256SUMS') -OutFile $checksums -ErrorAction Stop
}
$entries = @(Get-Content -LiteralPath $checksums | Where-Object { $_ -match '^([a-fA-F0-9]{64})\s+\*?ubuntu-26\.04\.1-live-server-amd64\.iso$' })
if ($entries.Count -ne 1) { throw 'Expected exactly one checksum entry for Ubuntu ISO.' }
$entries[0] -match '^([a-fA-F0-9]{64})' | Out-Null
$expected = $Matches[1]
foreach ($candidate in ($isoCandidates | Select-Object -Unique)) {
  if (-not (Test-Path -LiteralPath $candidate -PathType Leaf)) { continue }
  if (-not $Quiet) { Write-Host "Checking existing ISO: $candidate" }
  if ((Get-FileHash -LiteralPath $candidate -Algorithm SHA256).Hash -ieq $expected) {
    if (-not $Quiet) { Write-Host 'PASS: Reusing verified Ubuntu ISO. No download needed.' }
    Write-Output $candidate
    exit 0
  }
  if (-not $Quiet) { Write-Host 'WARNING: Existing ISO checksum mismatch; skipping.' }
}
throw 'Existing Ubuntu ISO not found or checksum mismatch. No automatic 3 GB re-download. Keep the previous engine folder or provide its ISO.'
