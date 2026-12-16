@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0\..\.."
echo ========================================================
echo  RETRO FPS FACTORY - REAL GAMEPLAY FPS BENCHMARK
echo ========================================================
echo.
echo This measures the actual sector cathedral game, not the legacy renderer.
echo Play normally for at least 30 seconds, then press ESC to exit.
echo The game uses its existing VSync setting, so FPS may be capped.
echo.
set "EXE=%CD%\dist\RetroFPS\retro_fps_sector_demo.exe"
if not exist "%EXE%" (
 echo ERROR: Game not built. Use START_HERE.bat option 3 first.
 pause
 exit /b 1
)
set "RETRO_FPS_BENCHMARK=1"
pushd "%CD%\dist\RetroFPS"
"%EXE%"
set "RC=%ERRORLEVEL%"
if exist "retro_fps_sector_fps.csv" (
 copy /Y "retro_fps_sector_fps.csv" "%CD%\reports\retro_fps_sector_fps.csv" >nul
 echo.
 echo Results: reports\retro_fps_sector_fps.csv
 echo This report will be included automatically in the next CATHEDRAL_SEND_TO_CHATGPT.zip
) else (
 echo ERROR: No FPS data produced. Run for at least five seconds.
)
popd
if not "%RC%"=="0" echo Game exit code: %RC%
pause
exit /b %RC%
