@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0..\.."
if not exist "dist\RetroFPS\retro_fps_sector_demo.exe" (
 echo No executable found. Building automatically for interactive exploration...
 if not exist "tools\build_msvc_cmd.bat" (echo ERROR: Missing build script. & exit /b 90)
 call "tools\build_msvc_cmd.bat"
 if errorlevel 1 (echo ERROR: Automatic build failed. & exit /b 1)
 if not exist "dist\RetroFPS\retro_fps_sector_demo.exe" (echo ERROR: Build completed without cathedral executable. & exit /b 1)
)
echo =========================================================
echo   INTERACTIVE CATHEDRAL INSPECTION - SEED 18484
echo =========================================================
echo This opens the actual game renderer for manual exploration.
echo WASD: move   MOUSE: look   ESC: close
 echo F8: architectural wireframe   F9: hide wall backing
 echo F10/F11/F12: existing renderer diagnostics
 echo NOTE: the generated map includes cathedral rooms but does not
 echo guarantee the player starts inside a cathedral room.
echo Option 6 remains the automatic one-file reporting workflow.
echo.
pushd "dist\RetroFPS"
"retro_fps_sector_demo.exe" --seed 18484
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%
