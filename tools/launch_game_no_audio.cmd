@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "RETRO_FPS_DISABLE_AUDIO=1"
cd /d "%~dp0..\dist\RetroFPS"
if not exist "retro_fps.exe" (
  echo ERROR: Game executable missing. Run build_windows.bat first.
  pause
  exit /b 1
)
"retro_fps.exe"
set "RFF_EXIT=%ERRORLEVEL%"
if not "%RFF_EXIT%"=="0" (echo ERROR: Game exited with code %RFF_EXIT% & pause)
exit /b %RFF_EXIT%
