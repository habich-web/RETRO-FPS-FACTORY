param([string]$ToolsDir = (Join-Path $PSScriptRoot 'cache'), [string]$Version = '3.31.10', [switch]$Offline)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$ToolsDir = [IO.Path]::GetFullPath($ToolsDir)
$name = "cmake-$Version-windows-x86_64.zip"
$folder = "cmake-$Version-windows-x86_64"
$cmake = Join-Path $ToolsDir "$folder\bin\cmake.exe"
$base = "https://github.com/Kitware/CMake/releases/download/v$Version"
$zip = Join-Path $ToolsDir $name
$hashfile = Join-Path $ToolsDir "cmake-$Version-SHA-256.txt"
$marker = Join-Path $ToolsDir "$folder\.rff_verified_sha256"
New-Item -ItemType Directory -Force -Path $ToolsDir | Out-Null
if ((Test-Path $cmake) -and (Test-Path $marker)) {
    $recorded = (Get-Content $marker -Raw).Trim()
    if ($recorded -match '^[A-Fa-f0-9]{64}$' -and (Test-Path $zip) -and ((Get-FileHash $zip -Algorithm SHA256).Hash -eq $recorded)) {
        Write-Output $cmake
        exit 0
    }
}
if ($Offline) { throw "Offline mode: verified CMake $Version is not cached in $ToolsDir" }
$web = @{ UseBasicParsing = $true; MaximumRedirection = 8 }
try {
    # Fetch official manifest on every online bootstrap before trusting archive.
    Invoke-WebRequest "$base/cmake-$Version-SHA-256.txt" -OutFile $hashfile @web
    $match = Get-Content $hashfile | Where-Object { $_ -match ('^[a-fA-F0-9]{64}\s+\*?' + [regex]::Escape($name) + '$') } | Select-Object -First 1
    if (!$match) { throw 'Official CMake checksum entry missing' }
    $expected = ($match -split '\s+')[0].ToUpperInvariant()
    if (!(Test-Path $zip) -or (Get-FileHash $zip -Algorithm SHA256).Hash -ne $expected) {
        if (Test-Path $zip) { Remove-Item $zip -Force }
        Invoke-WebRequest "$base/$name" -OutFile $zip @web
    }
    if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne $expected) { throw 'CMake archive SHA-256 mismatch' }
    if (Test-Path (Join-Path $ToolsDir $folder)) { Remove-Item (Join-Path $ToolsDir $folder) -Recurse -Force }
    Expand-Archive -Path $zip -DestinationPath $ToolsDir -Force
    if (!(Test-Path $cmake)) { throw 'CMake executable missing after extraction' }
    Set-Content -Path $marker -Value $expected -NoNewline
    Write-Output $cmake
} catch {
    Write-Error "CMake bootstrap: $($_.Exception.Message)"
    exit 1
}
