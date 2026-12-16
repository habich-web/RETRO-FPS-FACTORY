$ErrorActionPreference = 'Stop'
$root = 'C:\Users\WDAGUtilityAccount\Desktop\RETRO_FPS_FACTORY'
if ($env:USERNAME -ne 'WDAGUtilityAccount' -or -not (Test-Path (Join-Path $root 'tools\multi_agent_coordinator.py'))) {
    Write-Host 'BLOCKED: This launcher must run inside Windows Sandbox with the expected mapped project.'
    exit 2
}
Set-Location $root
$env:TEMP = Join-Path $root 'tools\cache\agent32_tmp'
$env:TMP = $env:TEMP
$env:TMPDIR = $env:TEMP
$env:XDG_CACHE_HOME = Join-Path $root 'tools\cache\xdg'
$env:PIP_CACHE_DIR = Join-Path $root 'tools\cache\pip'
$env:npm_config_cache = Join-Path $root 'tools\cache\npm'
$env:RETRO_FPS_WINDOWS_SANDBOX = '1'
New-Item -ItemType Directory -Force -Path $env:TEMP | Out-Null
Write-Host 'RETRO FPS FACTORY - SANDBOXED FOUR AGENTS'
Write-Host 'The sandbox is disposable. Only the mapped project folder persists on your host.'
Write-Host 'First startup may require installing tools and logging in to Codex inside the sandbox.'
function HasCommand($name) { return [bool](Get-Command $name -ErrorAction SilentlyContinue) }
if (-not (HasCommand 'winget') -and (-not (HasCommand 'py') -or -not (HasCommand 'git') -or -not (HasCommand 'node'))) {
    Write-Host 'BLOCKED: Windows Sandbox has no winget and is missing required development tools.'
    Write-Host 'Install Python 3, Git and Node.js inside the sandbox before rerunning this script.'
    Read-Host 'Press Enter to close this setup window'; exit 2
}
if (HasCommand 'winget') {
    if (-not (HasCommand 'py')) { winget install --id Python.Python.3.13 -e --accept-package-agreements --accept-source-agreements --silent }
    if (-not (HasCommand 'git')) { winget install --id Git.Git -e --accept-package-agreements --accept-source-agreements --silent }
    if (-not (HasCommand 'node')) { winget install --id OpenJS.NodeJS.LTS -e --accept-package-agreements --accept-source-agreements --silent }
}
$env:PATH = [Environment]::GetEnvironmentVariable('PATH','Machine') + ';' + [Environment]::GetEnvironmentVariable('PATH','User') + ';' + $env:PATH
if (-not (HasCommand 'py') -or -not (HasCommand 'git') -or -not (HasCommand 'npm')) {
    Write-Host 'BLOCKED: Python, Git or npm is not available after setup. No agents were started.'
    Read-Host 'Press Enter to close'; exit 2
}
if (-not (HasCommand 'codex')) {
    & npm.cmd install -g '@openai/codex'
    $env:PATH += ';' + (Join-Path $env:APPDATA 'npm')
}
if (-not (HasCommand 'codex')) { Write-Host 'BLOCKED: Codex CLI unavailable'; Read-Host 'Press Enter'; exit 2 }
Write-Host 'Checking Codex login. Sandbox credentials are temporary and may need a new login.'
& codex.cmd login status
if ($LASTEXITCODE -ne 0) {
    Write-Host 'Please authenticate Codex inside the sandbox.'
    & codex.cmd login
    if ($LASTEXITCODE -ne 0) { Write-Host 'BLOCKED: Codex authentication failed'; Read-Host 'Press Enter'; exit 2 }
}
Write-Host 'Starting coordinator inside Windows Sandbox...'
& py -3 -u (Join-Path $root 'tools\multi_agent_coordinator.py')
Write-Host "Coordinator finished with exit code $LASTEXITCODE"
Read-Host 'Press Enter to close'
