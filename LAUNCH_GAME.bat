@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0"
rem v1.84: this is the sector cathedral renderer; F8/F9 are implemented here.
set "EXE=%CD%\dist\RetroFPS\retro_fps_sector_demo.exe"
if not exist "%EXE%" (
 echo ERROR: Current sector game not built: "%EXE%"
 echo Run START_HERE.bat option 1 to build the current engine.
 pause
 exit /b 1
)
set "RETRO_FPS_DISABLE_AUDIO="
pushd "%CD%\dist\RetroFPS"
"%EXE%" %*
set "RC=%ERRORLEVEL%"
popd
if not "%RC%"=="0" (
 echo ERROR: Game exit code %RC%.
 echo If you pressed ESC, this may indicate a shutdown memory issue.
 pause
)
exit /b %RC%
