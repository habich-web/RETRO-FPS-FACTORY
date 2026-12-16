# Agent 3.5.5 - One-action VM start, SSH readiness and Codex device sign-in.
# No host-side Codex, shared folders, password capture, or VM recreation.
$ErrorActionPreference = 'Stop'
$vm = 'RetroFPS-Agent33-Isolated'
$vbox = Join-Path $env:ProgramFiles 'Oracle\VirtualBox\VBoxManage.exe'
$key = Join-Path $env:USERPROFILE '.ssh\retrofps_agent'
$ssh = (Get-Command ssh.exe -ErrorAction Stop).Source
. (Join-Path $PSScriptRoot 'SSH_AGENT_CACHE.ps1')
if (!(Test-Path -LiteralPath $vbox)) { throw 'VirtualBox executable missing.' }
if (!(Test-Path -LiteralPath $key)) { throw 'Dedicated SSH key missing. Existing setup is required.' }
$listing = & $vbox list vms 2>&1
if ($LASTEXITCODE -ne 0) { throw 'Cannot list VirtualBox machines.' }
$matches = @($listing | Where-Object { $_ -match '^"RetroFPS-Agent33-Isolated"\s+\{[0-9a-fA-F-]+\}' })
if ($matches.Count -ne 1) { throw 'Expected existing Ubuntu VM is missing or ambiguous. No new VM will be created.' }
$info = & $vbox showvminfo $vm --machinereadable 2>&1
if ($LASTEXITCODE -ne 0) { throw 'Existing VM is inaccessible.' }
$stateLine = @($info | Where-Object { $_ -match '^VMState=' } | Select-Object -First 1)
if ($stateLine.Count -ne 1) { throw 'Cannot determine VM state.' }
$state = ([string]$stateLine[0] -split '=',2)[1].Trim('"')
$rules = @($info | Where-Object { $_ -match '^Forwarding\(' }) -join "`n"
if ($rules -notmatch '127\.0\.0\.1,2222,,22') { throw 'Loopback-only SSH forwarding is missing. No network settings changed.' }
if ($state -eq 'saved' -or $state -eq 'poweroff') {
  Write-Host 'Starting existing Ubuntu VM (no ISO download or reinstall)...'
  & $vbox startvm $vm --type headless
  if ($LASTEXITCODE -ne 0) { throw 'Unable to start existing VM.' }
} elseif ($state -ne 'running') { throw "VM state '$state' requires inspection; no changes made." }
# TCP connect alone is not SSH readiness: VirtualBox NAT can accept the socket
# before the Ubuntu sshd has booted. Require an actual SSH protocol banner.
Write-Host 'Waiting up to 180 seconds for Ubuntu SSH protocol readiness...'
$ready = $false
for ($i = 0; $i -lt 90; $i++) {
  $client = New-Object System.Net.Sockets.TcpClient
  try {
    $async = $client.BeginConnect('127.0.0.1', 2222, $null, $null)
    if ($async.AsyncWaitHandle.WaitOne(1200)) {
      $client.EndConnect($async)
      $client.ReceiveTimeout = 1500
      $stream = $client.GetStream()
      $buffer = New-Object byte[] 256
      $count = $stream.Read($buffer, 0, $buffer.Length)
      if ($count -gt 0) {
        $banner = [System.Text.Encoding]::ASCII.GetString($buffer, 0, $count)
        if ($banner.StartsWith('SSH-2.0-')) { $ready = $true; break }
      }
    }
  } catch { } finally { $client.Close() }
  Start-Sleep -Seconds 2
}
if (-not $ready) { throw 'Ubuntu SSH service did not become ready within 180 seconds. VM was preserved; retry safely.' }
# Allow sshd a brief stabilization window after its first banner.
Start-Sleep -Seconds 3
Write-Host 'SSH is reachable. Checking Codex session and launching device sign-in only if necessary.'
Write-Host 'Your SSH key passphrase may be requested. Browser approval is required only for a new Codex login.'
$opts = @('-tt', '-i', $key, '-p', '2222', '-o', 'IdentitiesOnly=yes', '-o', 'PasswordAuthentication=no', '-o', 'StrictHostKeyChecking=yes', '-o', 'ConnectTimeout=30', '-o', 'ServerAliveInterval=15', '-o', 'ServerAliveCountMax=4')
# Single SSH connection reduces repeated passphrase prompts. Never print or save device codes.
$guest = 'set -e; test "$(id -un)" = retrofps; if ! command -v codex >/dev/null 2>&1; then echo "CODEX_MISSING: Run provisioning from menu option 3."; exit 42; fi; if codex login status >/dev/null 2>&1; then echo "PASS: Codex already authenticated in Ubuntu."; exit 0; fi; echo "Codex sign-in required. Open the displayed official URL in Windows and approve there."; codex login --device-auth; codex login status >/dev/null 2>&1 && echo "PASS: Codex authenticated in Ubuntu."'
& $ssh @opts 'retrofps@127.0.0.1' $guest
if ($LASTEXITCODE -ne 0) { throw "Guest Codex login was not completed (exit $LASTEXITCODE). You can retry safely." }
Write-Host 'No coding agents were started. Your existing VM and source files were preserved.'
