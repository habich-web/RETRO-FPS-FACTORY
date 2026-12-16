@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Called from project root. This external batch avoids CALL :label failures.
if "%~4"=="" (echo ERROR: capture requires filename room yaw pitch & exit /b 9)
if exist "reports\cathedral_visual\%~1" del /q "reports\cathedral_visual\%~1"
pushd "dist\RetroFPS" || exit /b 8
"retro_fps_sector_demo.exe" --seed 18484 --capture "..\..\reports\cathedral_visual\%~1" --capture-cathedral-room %~2 --capture-yaw-deg %~3 --capture-pitch-deg %~4 > "..\..\reports\cathedral_visual\%~1.log" 2>&1
set "RC=%ERRORLEVEL%"
popd
if not "%RC%"=="0" (echo ERROR: capture %~1 failed with code %RC% & exit /b %RC%)
if not exist "reports\cathedral_visual\%~1" (echo ERROR: capture %~1 missing & exit /b 3)
exit /b 0
