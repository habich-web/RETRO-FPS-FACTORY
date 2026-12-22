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
rem A gameplay benchmark must not inherit diagnostic tracing from a parent shell.
rem Keep all audit switches opt-in for dedicated visual/geometry investigations only.
set "RETRO_FPS_GEOMETRY_PROBE="
set "RETRO_FPS_SURFACE_OWNER_PROBE="
set "RETRO_FPS_ARCH_TRACE="
set "RETRO_FPS_PORTAL_AUDIT="
set "RETRO_FPS_PORTAL_STEP_AUDIT="
set "RETRO_FPS_PRIMITIVE_AUDIT="
set "RETRO_FPS_WALL_AUDIT="
set "RETRO_FPS_NEUTRAL_WALL_PROBE="
set "RETRO_FPS_WALL_MATERIAL_PROBE="
set "RETRO_FPS_LEGACY_CATHEDRAL_ORDINARY_WALLS="
set "RETRO_FPS_FLAT_WALL_PROBE="
set "RETRO_FPS_VAULT_ROOM="
set "RETRO_FPS_ISOLATE_PASS="
set "RETRO_FPS_CAPTURE_ARCH_MODE="
set "RETRO_FPS_CEILING_ROOM="
set "RETRO_FPS_WALL_ROOM="
set "RETRO_FPS_WALL_INDEX="
set "RETRO_FPS_WALL_LEDGER="
set "RETRO_FPS_ISOLATE_ARCHITECTURE="
set "RETRO_FPS_ORNAMENT_ROOM="
set "RETRO_FPS_HIDE_ASSEMBLIES="
set "RETRO_FPS_VISUAL_PROBE="
set "RETRO_FPS_DEPTH_OCCUPANCY_PROBE="
set "RETRO_FPS_ROOF_RAY_PROBE="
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
