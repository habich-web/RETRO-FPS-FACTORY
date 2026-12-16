$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$script = Join-Path $PSScriptRoot 'GUEST_BOOTSTRAP.sh'
$vmStorageRoot = Join-Path $env:LOCALAPPDATA 'RetroFPSFactory\AgentVM'
$outDir = Join-Path $vmStorageRoot 'bootstrap'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$iso = Join-Path $outDir 'retrofps-bootstrap.iso'
$mk = Join-Path ${env:ProgramFiles} 'Oracle\VirtualBox\VBoxManage.exe'
if (!(Test-Path $mk)) { throw 'VirtualBox not found' }
# VBoxManage medium creation is not an ISO authoring tool. Require a verified ISO builder.
$oscdimg = Get-Command oscdimg.exe -ErrorAction SilentlyContinue
if (!$oscdimg) { Write-Host 'BLOCKED: ISO authoring tool not installed. No changes made to VM.'; exit 2 }
& $oscdimg.Source -n -m -o $PSScriptRoot $iso
if ($LASTEXITCODE -ne 0) { throw 'ISO creation failed' }
Write-Host "Bootstrap media: $iso"
Write-Host 'This ISO does not run automatically. Inspect and execute GUEST_BOOTSTRAP.sh in Ubuntu.'
