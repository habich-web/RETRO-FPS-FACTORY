$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$feature = Get-WindowsOptionalFeature -Online -FeatureName Containers-DisposableClientVM -ErrorAction SilentlyContinue
if (-not $feature -or $feature.State -ne 'Enabled') {
    Write-Host 'BLOCKED: Windows Sandbox feature is not enabled or not available on this Windows edition.'
    Write-Host 'Windows Sandbox requires a supported Windows edition, virtualization and the optional feature enabled.'
    Write-Host 'Enable the Windows Sandbox optional feature in Windows Features, restart if prompted, and retry.'
    exit 2
}
$exe = Join-Path $env:WINDIR 'System32\WindowsSandbox.exe'
if (-not (Test-Path $exe)) { Write-Host 'BLOCKED: WindowsSandbox.exe was not found.'; exit 2 }
$xmlRoot = [System.Security.SecurityElement]::Escape($root)
$inside = 'C:\Users\WDAGUtilityAccount\Desktop\RETRO_FPS_FACTORY\tools\sandbox\BOOTSTRAP_IN_SANDBOX.ps1'
$command = [System.Security.SecurityElement]::Escape(('powershell.exe -NoProfile -ExecutionPolicy Bypass -File "' + $inside + '"'))
$xml = @"
<Configuration>
  <MappedFolders>
    <MappedFolder>
      <HostFolder>$xmlRoot</HostFolder>
      <SandboxFolder>C:\Users\WDAGUtilityAccount\Desktop\RETRO_FPS_FACTORY</SandboxFolder>
      <ReadOnly>false</ReadOnly>
    </MappedFolder>
  </MappedFolders>
  <Networking>Enable</Networking>
  <ClipboardRedirection>Disable</ClipboardRedirection>
  <PrinterRedirection>Disable</PrinterRedirection>
  <AudioInput>Disable</AudioInput>
  <VideoInput>Disable</VideoInput>
  <ProtectedClient>Enable</ProtectedClient>
  <LogonCommand><Command>$command</Command></LogonCommand>
</Configuration>
"@
$configDir = Join-Path $root 'tools\cache\agent32_sandbox'
New-Item -ItemType Directory -Force -Path $configDir | Out-Null
$configPath = Join-Path $configDir 'four_agents.wsb'
[System.IO.File]::WriteAllText($configPath, $xml, [System.Text.UTF8Encoding]::new($false))
Write-Host 'Launching Windows Sandbox. Only the project folder is mapped from the host.'
Write-Host 'NOTE: Project folder mapping is writable, and the sandbox can access the network.'
Start-Process -FilePath $exe -ArgumentList ('"' + $configPath + '"')
