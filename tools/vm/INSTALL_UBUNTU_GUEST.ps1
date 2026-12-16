param()
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$cache = Join-Path $env:LOCALAPPDATA 'RetroFPSFactory\AgentVM'
$vbox = Join-Path ${env:ProgramFiles} 'Oracle\VirtualBox\VBoxManage.exe'
$vm = 'RetroFPS-Agent33-Isolated'
if (-not (Test-Path -LiteralPath $vbox)) { Write-Host 'BLOCKED: VirtualBox not found.'; exit 2 }
$listing = @(& $vbox list vms 2>&1)
if ($LASTEXITCODE -ne 0) { Write-Host 'BLOCKED: VirtualBox list failed'; exit 2 }
if (-not (@($listing | Where-Object { [string]$_ -match '^"RetroFPS-Agent33-Isolated"\s+\{' }).Count)) {
 Write-Host 'BLOCKED: VM does not exist. Run the main setup first.'; exit 2
}
$stateLines = @(& $vbox showvminfo $vm --machinereadable 2>&1)
if ($LASTEXITCODE -ne 0) { Write-Host 'BLOCKED: Cannot inspect VM'; exit 2 }
$state = @($stateLines | Where-Object { [string]$_ -match '^VMState=' }) | Select-Object -First 1
if ($state -notmatch '^VMState="poweroff"$') {
 Write-Host "BLOCKED: VM must be powered off before unattended installation ($state)."
 Write-Host 'Close the VM using Power Off, then rerun START_FOUR_AGENTS.bat.'
 exit 2
}
$marker = Join-Path $cache 'unattended_attempted.marker'
if (Test-Path -LiteralPath $marker) {
 Write-Host 'BLOCKED: An unattended install was already attempted. Refusing to overwrite or repeat it.'
 Write-Host 'Inspect the VM manually. Delete the marker only after you confirm the guest is empty and wish to retry.'
 exit 2
}
try {
 $isoOutput = @(& powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'FIND_EXISTING_UBUNTU_ISO.ps1') -Quiet)
 if ($LASTEXITCODE -ne 0) { throw 'Existing ISO resolution failed.' }
 $iso = [string]($isoOutput | Select-Object -Last 1)
 if (-not (Test-Path -LiteralPath $iso -PathType Leaf)) { throw 'Resolved ISO missing.' }
} catch {
 Write-Host "BLOCKED: $($_.Exception.Message)"
 exit 2
}
Write-Host "PASS: Using existing verified Ubuntu ISO: $iso"
Write-Host 'NOTE: Publisher checksum downloaded over HTTPS, not independently GPG verified.'
Write-Host 'This installs Ubuntu into the existing VM disk. It does not share Windows folders.'
Write-Host 'VirtualBox unattended support for this Ubuntu version has NOT been verified on your Windows PC.'
Write-Host 'A temporary guest password will be passed to VBoxManage and can be visible to local process inspection.'
$approval = Read-Host 'Attempt unattended Ubuntu installation into this VM? [Y/N]'
if ($approval -ne 'Y') { exit 2 }
# Generate a random initial guest password. Do not store it in a file or logs.
$bytes = New-Object byte[] 24
[System.Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($bytes)
$password = [Convert]::ToBase64String($bytes).Replace('/','A').Replace('+','B')
Write-Host 'IMPORTANT: Write down this temporary Ubuntu guest password. It is displayed once:'
Write-Host $password
Read-Host 'Press Enter after recording the password' | Out-Null
# Fail closed on any attempt; never retry against a possibly installed guest automatically.
Set-Content -LiteralPath $marker -Value ('Attempt started ' + (Get-Date).ToString('o')) -Encoding UTF8
$args = @('unattended','install',$vm,'--iso='+$iso,'--user=retroagent','--password='+$password,'--full-user-name=RetroFPS Agent','--hostname=retroagent.local','--install-additions=false')
try {
 & $vbox @args
 $rc = $LASTEXITCODE
} finally {
 $password = $null
 $args = $null
}
if ($rc -ne 0) {
 Write-Host 'BLOCKED: VirtualBox unattended preparation failed. No host agents launched.'
 Write-Host 'See the VirtualBox error above. VM was not automatically started.'
 exit 2
}
Write-Host 'VirtualBox accepted unattended preparation. Starting VM.'
& $vbox startvm $vm --type gui
if ($LASTEXITCODE -ne 0) { Write-Host 'BLOCKED: VM failed to start.'; exit 2 }
Write-Host 'Ubuntu installation is now running in the VM. This may take time.'
Write-Host 'NOT VERIFIED: Guest OS completion, Codex setup, secure project transfer, and four-agent operation.'
