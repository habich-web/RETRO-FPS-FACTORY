# Agent 3.5.2: explicitly approved provisioning of the EXISTING Ubuntu VM.
# No VM creation, host folder shares, password storage, or host Codex execution.
$ErrorActionPreference = 'Stop'
$vm = 'RetroFPS-Agent33-Isolated'
$hostName = 'retrofps@127.0.0.1'
$port = '2222'
$key = Join-Path $env:USERPROFILE '.ssh\retrofps_agent'
$bootstrap = Join-Path $PSScriptRoot 'GUEST_BOOTSTRAP.sh'
$ssh = (Get-Command ssh.exe -ErrorAction Stop).Source
$scp = (Get-Command scp.exe -ErrorAction Stop).Source
$vbox = Join-Path $env:ProgramFiles 'Oracle\VirtualBox\VBoxManage.exe'
if (!(Test-Path -LiteralPath $vbox)) { throw 'VirtualBox missing' }
if (!(Test-Path -LiteralPath $key)) { throw "SSH private key missing: $key" }
if (!(Test-Path -LiteralPath $bootstrap)) { throw 'Guest bootstrap script missing' }
$info = & $vbox showvminfo $vm --machinereadable 2>&1
if ($LASTEXITCODE -ne 0 -or -not (@($info | Where-Object { $_ -eq 'VMState="running"' }).Count)) { throw 'Existing VM is not running; launch it with option 1 first.' }
$rules = @($info | Where-Object { $_ -match '^Forwarding\(' }) -join "`n"
if ($rules -notmatch '127\.0\.0\.1,2222,,22') { throw 'Expected loopback-only NAT SSH rule missing. No network settings changed.' }
$opts = @('-i', $key, '-p', $port, '-o', 'IdentitiesOnly=yes', '-o', 'PasswordAuthentication=no', '-o', 'StrictHostKeyChecking=yes', '-o', 'ConnectTimeout=10')
Write-Host 'Checking SSH key login and previously trusted host fingerprint...'
& $ssh @opts $hostName 'test "$(id -un)" = retrofps && command -v sudo >/dev/null && printf "GUEST_SSH_READY\n"'
if ($LASTEXITCODE -ne 0) { throw 'SSH key/host verification failed. No files transferred.' }
Write-Host 'Ready to upload reviewed provisioning script only. This will install Ubuntu packages and Codex CLI.'
$answer = Read-Host 'Proceed with Ubuntu guest provisioning? Type PROVISION'
if ($answer -cne 'PROVISION') { Write-Host 'Cancelled. No changes made.'; exit 0 }
$remote = 'retrofps@127.0.0.1:retrofps-guest-bootstrap.sh'
# scp uses uppercase -P, unlike ssh -p.
& $scp -i $key -P $port -o 'IdentitiesOnly=yes' -o 'PasswordAuthentication=no' -o 'StrictHostKeyChecking=yes' -- $bootstrap $remote
if ($LASTEXITCODE -ne 0) { throw 'SCP upload failed' }
Write-Host 'Running the guest bootstrap. Ubuntu sudo may request your Ubuntu password.'
& $ssh -tt @opts $hostName 'chmod 700 "$HOME/retrofps-guest-bootstrap.sh" && bash "$HOME/retrofps-guest-bootstrap.sh"'
if ($LASTEXITCODE -ne 0) { throw 'Guest provisioning failed; see the output above. It is safe to retry.' }
Write-Host 'PASS: Ubuntu provisioning completed. Codex login is NOT performed automatically.'
Write-Host 'To authenticate interactively, connect with SSH and run: codex login'
