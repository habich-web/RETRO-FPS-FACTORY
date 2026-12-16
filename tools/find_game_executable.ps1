param([Parameter(Mandatory=$true)][string]$ProjectRoot)
$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath($ProjectRoot).TrimEnd('\','/')
# The CMake target is retro_fps, but multi-config generators and staging can vary.
$paths=@('dist\RetroFPS\retro_fps.exe','dist\retro_fps.exe','build\retro_fps.exe','build\Release\retro_fps.exe','build\Debug\retro_fps.exe')
foreach($relative in $paths){
 $candidate=Join-Path $root $relative
 if(Test-Path -LiteralPath $candidate -PathType Leaf){Write-Output ([IO.Path]::GetFullPath($candidate));exit 0}
}
$candidates=@()
foreach($dir in @('dist','build')){
 $path=Join-Path $root $dir
 if(Test-Path -LiteralPath $path -PathType Container){
  $candidates+=@(Get-ChildItem -LiteralPath $path -File -Recurse -ErrorAction SilentlyContinue | Where-Object { $_.Name -ieq 'retro_fps.exe' })
 }
}
if($candidates.Count -eq 0){[Console]::Error.WriteLine('ERROR: retro_fps.exe not found in project dist/ or build/. Inspect build_log.txt for the first ERROR or FAILED line.');exit 2}
$chosen=$candidates | Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
Write-Output $chosen.FullName
