$ErrorActionPreference = 'Stop'
$vmName = 'RetroFPS-Agent33-Isolated'
$vbox = Join-Path $env:ProgramFiles 'Oracle\VirtualBox\VBoxManage.exe'
if (!(Test-Path -LiteralPath $vbox)) { throw 'VirtualBox executable not found.' }
# list vms is reliable even when an old, inaccessible registration exists.
$raw = & $vbox list vms 2>&1
if ($LASTEXITCODE -ne 0) { throw "VirtualBox VM listing failed: $raw" }
$matches = @($raw | Where-Object { $_ -match '^"RetroFPS-Agent33-Isolated"\s+\{([0-9a-fA-F-]+)\}' })
if ($matches.Count -ne 1) { throw "Expected one registered VM named $vmName; found $($matches.Count). No VM created or deleted." }
$uuid = [regex]::Match([string]$matches[0], '\{([0-9a-fA-F-]+)\}').Groups[1].Value
$info = & $vbox showvminfo $uuid --machinereadable 2>&1
if ($LASTEXITCODE -ne 0) { throw "Registered VM is inaccessible: $info" }
$stateLine = @($info | Where-Object { $_ -match '^VMState=' } | Select-Object -First 1)
if ($stateLine.Count -ne 1) { throw 'Could not determine VM state; no action taken.' }
$state = ([string]$stateLine[0] -split '=',2)[1].Trim('"')
Write-Host "Existing VM: $vmName ($uuid); state=$state"
if ($state -eq 'running') { Write-Host 'Already running. Switch to the VirtualBox window.'; exit 0 }
if ($state -ne 'poweroff' -and $state -ne 'saved') { throw "VM state $state requires manual inspection; no changes made." }
$answer = Read-Host 'Start existing Ubuntu VM now? [Y/N]'
if ($answer -notmatch '^[Yy]$') { exit 0 }
& $vbox startvm $uuid --type gui
if ($LASTEXITCODE -ne 0) { throw 'VirtualBox failed to start the existing VM.' }
Write-Host 'VM started. No host agents were launched.'
