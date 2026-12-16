$ErrorActionPreference = 'Stop'
$vmName = 'RetroFPS-Agent33-Isolated'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$vmStorageRoot = Join-Path $env:LOCALAPPDATA 'RetroFPSFactory\AgentVM'
$vmHome = Join-Path $vmStorageRoot 'virtual_machine'
$isoHome = Join-Path $vmStorageRoot 'ubuntu_iso'
# Use the maintained Ubuntu 24.04 LTS release directory and select the ISO
# actually listed in its publisher checksum manifest (no guessed filename).
$baseUrl = 'https://releases.ubuntu.com/24.04/'
$isoName = $null
$iso = $null
$vb = Join-Path ${env:ProgramFiles} 'Oracle\VirtualBox\VBoxManage.exe'
function Fail([string]$message) { Write-Host "BLOCKED: $message"; exit 2 }
function RunVBox([string[]]$arguments) {
  & $vb @arguments
  if ($LASTEXITCODE -ne 0) { throw "VirtualBox command failed: $($arguments[0])" }
}
function Get-VMs {
  $lines = @(& $vb list vms 2>&1)
  if ($LASTEXITCODE -ne 0) { Fail 'Unable to list VirtualBox machines.' }
  return @($lines)
}
function Find-VM([string[]]$lines) {
  foreach ($line in $lines) {
    if ([string]$line -match '\{([0-9a-fA-F-]{36})\}\s*$') {
      $id = $Matches[1]
      if ([string]$line -match ('^"' + [regex]::Escape($vmName) + '"\s+')) { return $id }
      # Inaccessible machines may appear as <inaccessible> {uuid}.
      if ($id -eq '779fd61d-5005-4ebe-a4f3-895b9ab12f3d') { return $id }
    }
  }
  return $null
}
Write-Host 'RETRO FPS FACTORY AGENT 3.4.10 - ISO SELECTION FIX'
Write-Host 'VM data will live in LOCALAPPDATA, independent of extracted engine releases.'
Write-Host 'No host Codex workers or shared host folders will be enabled.'
if (-not (Test-Path -LiteralPath $vb -PathType Leaf)) { Fail 'VirtualBox is not installed.' }
RunVBox @('--version')
New-Item -ItemType Directory -Force -Path $vmHome,$isoHome | Out-Null
$registered = Get-VMs
$id = Find-VM $registered
if ($id) {
  # A stale/inaccessible registration is an expected recovery condition.
  # PowerShell 5 promotes native stderr to a terminating error under Stop.
  # Probe with a temporary non-terminating error preference, then restore it.
  $previousErrorPreference = $ErrorActionPreference
  try {
    $ErrorActionPreference = 'Continue'
    $null = & $vb showvminfo $id --machinereadable 2>$null
    $vmProbeExitCode = $LASTEXITCODE
  } finally {
    $ErrorActionPreference = $previousErrorPreference
  }
  if ($vmProbeExitCode -eq 0) {
    Write-Host "PASS: Existing accessible VM found ($id). No VM or ISO download required."
    Write-Host 'Launch or install Ubuntu using the existing VM; no agents are started.'
    exit 0
  }
  Write-Host "RECOVERY: Inaccessible VM registration found ($id)."
  Write-Host 'This operation unregisters the BROKEN entry only. It does NOT delete VM files.'
  $approval = Read-Host 'Unregister inaccessible VM entry? [Y/N]'
  if ($approval -ne 'Y') { Fail 'User declined unregister.' }
  # --delete is intentionally prohibited.
  RunVBox @('unregistervm',$id)
}
# Find an existing disk or config in the persistent directory before creating anything.
$configs = @(Get-ChildItem -LiteralPath $vmHome -Filter '*.vbox' -File -Recurse -ErrorAction SilentlyContinue)
if ($configs.Count -eq 1) {
  $approval = Read-Host 'Found persistent VM configuration. Register it? [Y/N]'
  if ($approval -ne 'Y') { Fail 'User declined registration.' }
  RunVBox @('registervm',$configs[0].FullName)
  Write-Host 'PASS: Existing VM re-registered. No ISO downloaded.'
  exit 0
}
if ($configs.Count -gt 1) { Fail 'Multiple persistent VM configurations; refusing to guess.' }
$disks = @(Get-ChildItem -LiteralPath $vmHome -Filter '*.vdi' -File -Recurse -ErrorAction SilentlyContinue)
if ($disks.Count -gt 0) { Fail 'Orphan VDI disk found. Manual recovery required; no new VM created.' }
# Discover the current ISO filename from the published manifest, not a guessed
# point-release name. This avoids the earlier "Expected ISO checksum missing" error.
Write-Host 'Fetching official Ubuntu 24.04 LTS checksum manifest over HTTPS...'
try {
  $manifestResponse = Invoke-WebRequest -Uri ($baseUrl + 'SHA256SUMS') -UseBasicParsing -ErrorAction Stop
  $manifest = $manifestResponse.Content
} catch { Fail "Checksum manifest unavailable: $($_.Exception.Message)" }
# Windows PowerShell 5.1 may return the checksum file as byte[] (application/octet-stream).
# Casting byte[] to [string] produces 'System.Byte[]', losing all newlines.
# Decode raw bytes explicitly as UTF-8, and accept string content as-is.
if ($manifest -is [byte[]]) {
  $manifestText = [System.Text.Encoding]::UTF8.GetString($manifest)
} elseif ($manifest -is [string]) {
  $manifestText = $manifest
} else {
  Fail "Unexpected checksum manifest response type: $($manifest.GetType().FullName)"
}
# Parse publisher checksum lines individually, allowing CRLF, ./ prefixes and
# common SHA256SUMS spacing conventions. Never trust a guessed ISO checksum.
$isoEntries = @()
foreach ($line in ($manifestText -split "\r?\n")) {
  $m = [regex]::Match($line.Trim(), '(?i)^([a-f0-9]{64})\s+\*?(?:\./)?(ubuntu-24\.04(?:\.\d+)?-live-server-amd64\.iso)\s*$')
  if ($m.Success) {
    $isoEntries += [pscustomobject]@{ Hash=$m.Groups[1].Value.ToLowerInvariant(); Name=$m.Groups[2].Value }
  }
}
if ($isoEntries.Count -lt 1) {
  Write-Host "DIAGNOSTIC: Manifest length=$($manifestText.Length); lines=$(($manifestText -split "\r?\n").Count); matches=$($isoEntries.Count)"
  Write-Host 'DIAGNOSTIC: Ubuntu server ISO names in manifest (if any):'
  foreach ($name in @([regex]::Matches($manifestText, 'ubuntu-[0-9.]+-live-server-amd64\.iso') | ForEach-Object Value | Select-Object -Unique -First 8)) { Write-Host "  $name" }
  Fail 'Could not uniquely identify Ubuntu 24.04 LTS Server AMD64 ISO in official SHA256SUMS. No download attempted.'
}
# Sort numeric point-release versions, newest first. Prefer a checksum-valid ISO
# already present in persistent or neighboring engine caches over a new download.
$isoEntries = @($isoEntries | Sort-Object -Property @{Expression={
  $m = [regex]::Match($_.Name, '^ubuntu-24\.04(?:\.(\d+))?-')
  if ($m.Success -and $m.Groups[1].Success) { [int]$m.Groups[1].Value } else { 0 }
}} -Descending)
$parent = Split-Path -Parent $root
$folders = @($root) + @(Get-ChildItem -LiteralPath $parent -Directory -ErrorAction SilentlyContinue | ForEach-Object FullName)
$validISO = $null
$selected = $null
foreach ($entry in $isoEntries) {
  $paths = New-Object 'System.Collections.Generic.List[string]'
  $paths.Add((Join-Path $isoHome $entry.Name))
  foreach ($folder in $folders) {
    $paths.Add((Join-Path $folder ('tools\cache\agent33_vm\ubuntu_iso\' + $entry.Name)))
  }
  foreach ($candidate in ($paths | Select-Object -Unique)) {
    if (-not (Test-Path -LiteralPath $candidate -PathType Leaf)) { continue }
    Write-Host "Verifying existing ISO: $candidate"
    if ((Get-FileHash -LiteralPath $candidate -Algorithm SHA256).Hash.ToLowerInvariant() -eq $entry.Hash) {
      $validISO = $candidate
      $selected = $entry
      break
    }
  }
  if ($validISO) { break }
}
if (-not $selected) { $selected = $isoEntries[0] }
$isoName = $selected.Name
$expected = $selected.Hash
$iso = Join-Path $isoHome $isoName
Write-Host "Selected Ubuntu ISO: $isoName"
if (-not $validISO) {
  Write-Host 'No previously downloaded, checksum-valid ISO found.'
  $approval = Read-Host 'Download Ubuntu ISO ONCE into persistent storage (about 3 GB)? [Y/N]'
  if ($approval -ne 'Y') { Fail 'No verified ISO. Download declined.' }
  $partial = $iso + '.partial'
  try {
    Invoke-WebRequest -Uri ($baseUrl + $isoName) -OutFile $partial -UseBasicParsing -ErrorAction Stop
    if ((Get-FileHash -LiteralPath $partial -Algorithm SHA256).Hash.ToLowerInvariant() -ne $expected) { throw 'ISO SHA256 mismatch' }
    Move-Item -LiteralPath $partial -Destination $iso -Force
    $validISO = $iso
  } catch { Fail "ISO download/verification failed: $($_.Exception.Message)" }
}
Write-Host "PASS: Verified Ubuntu ISO: $validISO"
Write-Host 'NOTE: HTTPS checksum verified; publisher GPG signature not independently verified.'
$ramGB = [math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory/1GB,1)
if ($ramGB -lt 12) { Fail "Only $ramGB GB RAM detected. Minimum for this configuration: 12 GB." }
$drive = Get-PSDrive -Name ([IO.Path]::GetPathRoot($vmHome).Substring(0,1))
if ($drive.Free -lt 50GB) { Fail 'Less than 50 GB free on persistent VM drive.' }
$approval = Read-Host 'Create new isolated VM and 40GB virtual disk in persistent storage? [Y/N]'
if ($approval -ne 'Y') { Fail 'VM creation declined.' }
try {
  RunVBox @('createvm','--name',$vmName,'--ostype','Ubuntu_64','--basefolder',$vmHome,'--register')
  RunVBox @('modifyvm',$vmName,'--memory','8192','--cpus','4','--nic1','nat','--clipboard-mode','disabled','--draganddrop','disabled','--audio-enabled','off','--usb-ohci','off','--usb-ehci','off','--usb-xhci','off')
  RunVBox @('storagectl',$vmName,'--name','SATA','--add','sata','--controller','IntelAhci')
  $diskPath = Join-Path $vmHome 'agent33.vdi'
  RunVBox @('createmedium','disk','--filename',$diskPath,'--size','40960','--format','VDI')
  RunVBox @('storageattach',$vmName,'--storagectl','SATA','--port','0','--device','0','--type','hdd','--medium',$diskPath)
  RunVBox @('storageattach',$vmName,'--storagectl','SATA','--port','1','--device','0','--type','dvddrive','--medium',$validISO)
} catch { Fail $_.Exception.Message }
Write-Host 'PASS: Persistent VM created. Ubuntu guest installation still required.'
Write-Host 'No host folders shared; no host Codex workers started.'
$approval = Read-Host 'Start the VM to view the Ubuntu installer? [Y/N]'
if ($approval -eq 'Y') { RunVBox @('startvm',$vmName,'--type','gui') }
exit 0
