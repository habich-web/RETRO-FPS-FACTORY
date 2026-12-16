# Agent 3.5.3: interactive Codex device login in the existing isolated Ubuntu guest.
# Does not capture credentials, tokens or device codes, or run Codex on Windows.
$ErrorActionPreference = 'Stop'
$vm = 'RetroFPS-Agent33-Isolated'
$key = Join-Path $env:USERPROFILE '.ssh\retrofps_agent'
$vbox = Join-Path $env:ProgramFiles 'Oracle\VirtualBox\VBoxManage.exe'
$ssh = (Get-Command ssh.exe -ErrorAction Stop).Source
if (!(Test-Path -LiteralPath $vbox)) { throw 'VirtualBox is not installed.' }
if (!(Test-Path -LiteralPath $key)) { throw "SSH key missing: $key" }
$info = & $vbox showvminfo $vm --machinereadable 2>&1
if ($LASTEXITCODE -ne 0 -or -not (@($info | Where-Object { $_ -eq 'VMState="running"' }).Count)) {
  throw 'Existing Ubuntu VM is not running. Use menu option 1 first.'
}
$rules = @($info | Where-Object { $_ -match '^Forwarding\(' }) -join "`n"
if ($rules -notmatch '127\.0\.0\.1,2222,,22') { throw 'Expected loopback-only SSH forwarding is missing.' }
$opts = @('-i', $key, '-p', '2222', '-o', 'IdentitiesOnly=yes', '-o', 'PasswordAuthentication=no', '-o', 'StrictHostKeyChecking=yes', '-o', 'ConnectTimeout=10')
$target = 'retrofps@127.0.0.1'
Write-Host 'Checking existing guest, SSH host identity, SSH key, and Codex CLI...'
& $ssh @opts $target 'test "$(id -un)" = retrofps && command -v codex >/dev/null && codex --version'
if ($LASTEXITCODE -ne 0) { throw 'SSH or Codex CLI check failed. Provision Ubuntu using option 3 first.' }
Write-Host 'Checking whether Codex is already authenticated...'
& $ssh @opts $target 'codex login status'
if ($LASTEXITCODE -eq 0) {
  Write-Host 'PASS: Codex is already authenticated in Ubuntu. No new login required.'
  exit 0
}
Write-Host ''
Write-Host 'Codex is not authenticated (or status check was inconclusive).'
Write-Host 'This will open interactive DEVICE AUTHORIZATION in the Ubuntu guest.'
Write-Host 'Open the URL shown in your WINDOWS browser and approve sign-in yourself.'
Write-Host 'Never share your device code, tokens, or password in chat.'
$answer = Read-Host 'Start guest Codex sign-in now? Type LOGIN'
if ($answer -cne 'LOGIN') { Write-Host 'Cancelled. No sign-in started.'; exit 0 }
# Interactive terminal is required for device login; no redirection/logging of sensitive output.
& $ssh -tt @opts $target 'codex login --device-auth'
if ($LASTEXITCODE -ne 0) { throw 'Interactive sign-in did not complete successfully. You can retry.' }
Write-Host 'Verifying Codex authentication inside Ubuntu...'
& $ssh @opts $target 'codex login status'
if ($LASTEXITCODE -ne 0) { throw 'Codex login status could not be verified; do not start agents yet.' }
Write-Host 'PASS: Codex authenticated in Ubuntu. No coding agents have been started.'
