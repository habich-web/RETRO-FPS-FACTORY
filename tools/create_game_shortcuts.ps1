param([Parameter(Mandatory=$true)][string]$ProjectRoot,[Parameter(Mandatory=$true)][string]$GameExe)
$ErrorActionPreference='Stop'
try {
 $root=[IO.Path]::GetFullPath($ProjectRoot).TrimEnd('\','/')
 if(-not(Test-Path -LiteralPath $GameExe -PathType Leaf)){throw "Missing executable: $GameExe"}
 $shell=New-Object -ComObject WScript.Shell
 foreach($entry in @(@('Play Retro FPS.lnk','Play Retro FPS.cmd','Normal game launch'),@('Play Retro FPS - No Audio.lnk','Play Retro FPS - No Audio.cmd','Game launch with audio disabled'))){
  $target=Join-Path $root $entry[1]
  if(-not(Test-Path -LiteralPath $target -PathType Leaf)){throw "Missing launcher: $target"}
  $path=Join-Path $root $entry[0]
  $shortcut=$shell.CreateShortcut($path)
  $shortcut.TargetPath=$env:ComSpec
  if(-not $shortcut.TargetPath){$shortcut.TargetPath=Join-Path $env:SystemRoot 'System32\cmd.exe'}
  $shortcut.Arguments='/d /c ""'+$target+'""'
  $shortcut.WorkingDirectory=$root
  $shortcut.IconLocation="$GameExe,0"
  $shortcut.Description=$entry[2]
  $shortcut.Save()
  if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw "Shortcut missing after Save: $path"}
  Write-Output "INFO: Created $path"
 }
 exit 0
} catch {Write-Error "Shortcut creation failed: $($_.Exception.Message)"; exit 1}
