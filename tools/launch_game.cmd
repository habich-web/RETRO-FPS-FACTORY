@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "MODE=%~1"
for %%I in ("%~dp0..") do set "ROOT=%%~fI"
set "GAME_EXE="
if exist "%ROOT%\dist\RetroFPS\retro_fps.exe" set "GAME_EXE=%ROOT%\dist\RetroFPS\retro_fps.exe"
if not defined GAME_EXE (
 echo ERROR: No retro_fps.exe found in dist or build. Run build_windows.bat first.
 pause
 exit /b 1
)
if /i "%MODE%"=="noaudio" (set "RETRO_FPS_DISABLE_AUDIO=1") else (set "RETRO_FPS_DISABLE_AUDIO=")
for %%I in ("%GAME_EXE%") do cd /d "%%~dpI"
"%GAME_EXE%"
set "GAME_RESULT=%ERRORLEVEL%"
if not "%GAME_RESULT%"=="0" (echo ERROR: Game exited with code %GAME_RESULT% & pause)
exit /b %GAME_RESULT%
