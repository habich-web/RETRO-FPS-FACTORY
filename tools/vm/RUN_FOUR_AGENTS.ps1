# Windows host: consent-gated source upload, isolated Ubuntu session, result download.
$ErrorActionPreference = 'Stop'
$base = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$sshKey = Join-Path $env:USERPROFILE '.ssh\retrofps_agent'
$ssh = (Get-Command ssh.exe -ErrorAction Stop).Source
$scp = (Get-Command scp.exe -ErrorAction Stop).Source
. (Join-Path $PSScriptRoot 'SSH_AGENT_CACHE.ps1')
if (!(Test-Path $sshKey)) { throw 'SSH key missing; provision first.' }
$session = 'run-' + (Get-Date -Format 'yyyyMMdd-HHmmss')
Write-Host 'Development will run in the isolated Ubuntu VM, not on Windows.'
Write-Host 'Source will be copied to Ubuntu. Codex agents may modify the guest copy.'
Write-Host 'Results are downloaded separately; existing Windows source is NOT overwritten.'
$approval = Read-Host 'To transfer source and run 3 agents plus reviewer, type RUN'
if ($approval -cne 'RUN') { Write-Host 'Cancelled; no source transferred.'; exit 0 }
# Guest sandbox bypass is never implicit. It reduces isolation *inside Ubuntu*.
# Require explicit opt-in and refuse any configured VirtualBox host shared folders.
$mode = 'sandboxed'
$modeChoice = Read-Host 'Ubuntu bubblewrap previously failed. Type GUEST ONLY to permit Codex without its inner sandbox (isolated VM only), or press Enter for fail-closed sandboxed mode'
if ($modeChoice -ceq 'GUEST ONLY') { $mode = 'guest-unsandboxed' }
if ($mode -eq 'guest-unsandboxed') {
  $vbox = Join-Path $env:ProgramFiles 'Oracle\VirtualBox\VBoxManage.exe'
  $vmInfo = & $vbox showvminfo 'RetroFPS-Agent33-Isolated' --machinereadable 2>&1
  if ($LASTEXITCODE -ne 0) { throw 'Cannot verify VirtualBox guest isolation.' }
  if (@($vmInfo | Where-Object { $_ -match '^SharedFolderNameMachineMapping|^SharedFolderPathMachineMapping|^SharedFolderNameTransientMapping|^SharedFolderPathTransientMapping' }).Count -gt 0) {
    throw 'Refusing guest-unsandboxed Codex: VirtualBox shared folders are configured.'
  }
  Write-Host 'WARNING: Codex can access files and services inside the Ubuntu VM. Windows host folders must remain unshared.'
}

# Reuse existing verified VM start and Codex login workflow.
& (Join-Path $PSScriptRoot 'ONE_CLICK_CODEX.ps1')
if ($LASTEXITCODE -ne 0) { throw 'Ubuntu/Codex readiness failed.' }
$stage = Join-Path $env:TEMP ('retrofps-' + $session)
New-Item -ItemType Directory -Path $stage -Force | Out-Null
try {
  $archive = Join-Path $stage 'source.tar.gz'
  $paths = @('engine','generator','tests','tools','assets','CMakeLists.txt','START_HERE.bat','LAUNCH_GAME.bat','STOP_AGENT.bat','START_FOUR_AGENTS.bat')
  $existing = @($paths | Where-Object { Test-Path (Join-Path $base $_) })
  if (!($existing -contains 'engine') -or !($existing -contains 'generator')) { throw 'Source root incomplete.' }
  $tar = (Get-Command tar.exe -ErrorAction Stop).Source
  Push-Location $base
  try { & $tar -czf $archive --exclude='*/.git/*' --exclude='*/node_modules/*' --exclude='*/__pycache__/*' --exclude='*/.env' --exclude='*/.ssh/*' --exclude='*/tools/cache/*' --exclude='*/build/*' @existing }
  finally { Pop-Location }
  if ($LASTEXITCODE -ne 0) { throw 'Failed to archive source.' }
  # Include a single top-level source directory expected by guest script.
  $wrapped = Join-Path $stage 'wrapped'
  New-Item -ItemType Directory -Path (Join-Path $wrapped 'RETRO_FPS_FACTORY') -Force | Out-Null
  & $tar -xf $archive -C (Join-Path $wrapped 'RETRO_FPS_FACTORY')
  if ($LASTEXITCODE -ne 0) { throw 'Source staging failed.' }
  $payload = Join-Path $stage 'payload.tar.gz'
  & $tar -czf $payload -C $wrapped RETRO_FPS_FACTORY
  if ($LASTEXITCODE -ne 0) { throw 'Source payload creation failed.' }
  $opts = @('-i',$sshKey,'-P','2222','-o','IdentitiesOnly=yes','-o','PasswordAuthentication=no','-o','StrictHostKeyChecking=yes','-o','ConnectTimeout=30')
  & $scp @opts $payload ('retrofps@127.0.0.1:agent-' + $session + '.tar.gz')
  if ($LASTEXITCODE -ne 0) { throw 'SCP upload failed.' }
  & $scp @opts (Join-Path $PSScriptRoot 'GUEST_AGENT_SESSION.sh') 'retrofps@127.0.0.1:guest_agent_session.sh'
  if ($LASTEXITCODE -ne 0) { throw 'Guest runner upload failed.' }
  & $scp @opts (Join-Path $PSScriptRoot 'GUEST_SANDBOX_REPAIR.sh') 'retrofps@127.0.0.1:guest_sandbox_repair.sh'
  if ($LASTEXITCODE -ne 0) { throw 'Guest sandbox repair helper upload failed.' }
  $sshOpts = @('-tt','-i',$sshKey,'-p','2222','-o','IdentitiesOnly=yes','-o','PasswordAuthentication=no','-o','StrictHostKeyChecking=yes','-o','ServerAliveInterval=30','-o','ServerAliveCountMax=10')
  & $ssh @sshOpts 'retrofps@127.0.0.1' ('bash ~/guest_sandbox_repair.sh run bash ~/guest_agent_session.sh ~/agent-' + $session + '.tar.gz ' + $session + ' ' + $mode)
  $guestExit = $LASTEXITCODE
  if ($guestExit -ne 0) {
    # Retrieve only diagnostics from the guest, even when the session failed.
    # No sudo, guest security changes, or host source replacement.
    $diagnosticDir = Join-Path $base ('AGENT_DIAGNOSTICS_' + $session)
    New-Item -ItemType Directory -Path $diagnosticDir -Force | Out-Null
    $diagOpts = @('-i',$sshKey,'-P','2222','-o','IdentitiesOnly=yes','-o','PasswordAuthentication=no','-o','StrictHostKeyChecking=yes','-o','ConnectTimeout=15')
    & $scp @diagOpts 'retrofps@127.0.0.1:retrofps_sessions/namespace-diagnostics/namespace-*.txt' $diagnosticDir
    if ($LASTEXITCODE -eq 0) {
      Write-Host ('BLOCKED: Guest diagnostics downloaded to ' + $diagnosticDir)
    } else {
      Write-Warning 'Could not retrieve guest diagnostics; originals remain inside Ubuntu.'
    }
    throw ('Guest session failed (exit ' + $guestExit + '). No Windows source replaced.')
  }
  $output = Join-Path $base ('AGENT_SESSION_' + $session + '_RESULT.tar.gz')
  & $scp @opts ('retrofps@127.0.0.1:retrofps_sessions/' + $session + '_result.tar.gz') $output
  if ($LASTEXITCODE -ne 0) { throw 'Result download failed; guest results preserved.' }
  & $tar -tzf $output | Out-Null
  if ($LASTEXITCODE -ne 0) { throw 'Downloaded archive integrity check failed.' }
  Write-Host ('PASS: Result archive saved: ' + $output)
  Write-Host 'Review the report and source before manually applying changes to Windows.'
} finally { Remove-Item $stage -Recurse -Force -ErrorAction SilentlyContinue }
