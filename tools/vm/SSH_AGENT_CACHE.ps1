# Best-effort SSH key caching. Never stores private-key passphrases or key material.
# A disabled ssh-agent service must not prevent development: fall back to standard SSH.
$sshAddCmd = Get-Command ssh-add.exe -ErrorAction SilentlyContinue
$keyPath = Join-Path $env:USERPROFILE '.ssh\retrofps_agent'
if (!(Test-Path -LiteralPath $keyPath)) { throw 'Dedicated SSH key is missing.' }
$script:RetroFpsSshAgentCached = $false
if ($null -eq $sshAddCmd) {
  Write-Warning 'ssh-add.exe unavailable; using ordinary SSH key authentication.'
  return
}
$sshAdd = $sshAddCmd.Source
$service = Get-Service -Name ssh-agent -ErrorAction SilentlyContinue
if ($null -eq $service) {
  Write-Warning 'Windows ssh-agent service unavailable; using ordinary SSH authentication.'
  return
}
if ($service.Status -ne 'Running') {
  try { Start-Service -Name ssh-agent -ErrorAction Stop }
  catch {
    Write-Host 'Windows ssh-agent needs administrator permission to start.'
    $consent = Read-Host 'Enable and start the Windows OpenSSH Authentication Agent service? [Y/N]'
    if ($consent -match '^[Yy]$') {
      try {
        # UAC handles the approval. No passwords or private keys are passed to the elevated process.
        $adminScript = 'Set-Service -Name ssh-agent -StartupType Manual -ErrorAction Stop; Start-Service -Name ssh-agent -ErrorAction Stop'
        $encoded = [Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes($adminScript))
        $proc = Start-Process -FilePath 'powershell.exe' -ArgumentList @('-NoProfile','-EncodedCommand',$encoded) -Verb RunAs -Wait -PassThru -ErrorAction Stop
        if ($proc.ExitCode -ne 0) { Write-Warning ('Elevated service setup returned exit ' + $proc.ExitCode) }
      } catch { Write-Warning ('Service setup not approved or failed: ' + $_.Exception.Message) }
    } else { Write-Host 'Administrator setup declined; continuing with standard SSH.' }
  }
}
$service = Get-Service -Name ssh-agent -ErrorAction SilentlyContinue
if ($null -eq $service -or $service.Status -ne 'Running') {
  Write-Warning 'ssh-agent is not running. Continuing; SSH may ask for the key passphrase per connection.'
  return
}
# Read the dedicated key fingerprint; do not trust the presence of unrelated agent identities.
$sshKeygenCmd = Get-Command ssh-keygen.exe -ErrorAction SilentlyContinue
if ($null -eq $sshKeygenCmd) {
  Write-Warning 'ssh-keygen.exe unavailable; continuing with ordinary SSH authentication.'
  return
}
$keyFingerprint = & $sshKeygenCmd.Source -lf ($keyPath + '.pub') 2>$null
if ($LASTEXITCODE -ne 0 -or -not $keyFingerprint) {
  Write-Warning 'Unable to identify SSH public key; continuing with ordinary SSH authentication.'
  return
}
$fp = ([string]($keyFingerprint | Select-Object -First 1) -split '\s+')[1]
# ssh-add -l can exit 1 when no keys are loaded; that is not a fatal error.
$existing = & $sshAdd -l 2>$null
if ((@($existing) -join "`n") -notmatch [regex]::Escape($fp)) {
  Write-Host 'Unlock your SSH key once to cache it securely in Windows ssh-agent:'
  & $sshAdd $keyPath
  if ($LASTEXITCODE -ne 0) {
    Write-Warning 'SSH key was not cached; continuing with standard SSH authentication.'
    return
  }
}
# Verify that the specific identity is now loaded; do not report success on add alone.
$loaded = & $sshAdd -l 2>$null
if ((@($loaded) -join "`n") -notmatch [regex]::Escape($fp)) {
  Write-Warning 'Dedicated SSH key not found in ssh-agent; continuing with standard SSH authentication.'
  return
}
$script:RetroFpsSshAgentCached = $true
Write-Host 'PASS: Dedicated SSH key is cached in Windows ssh-agent (no plaintext passphrase stored).'
