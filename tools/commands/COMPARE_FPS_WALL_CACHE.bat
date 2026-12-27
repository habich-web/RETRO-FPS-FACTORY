@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0\..\.."
if not exist "reports" mkdir "reports"
set "EXE=%CD%\dist\RetroFPS\retro_fps_sector_demo.exe"
if not exist "%EXE%" (echo ERROR: Missing compiled cathedral game. & exit /b 1)
for /f "usebackq delims=" %%V in ("VERSION") do set "EXPECTED_VERSION=%%V"
"%EXE%" --version > "reports\fps_executable_identity.txt"
findstr /X /C:"RETRO FPS FACTORY %EXPECTED_VERSION%" "reports\fps_executable_identity.txt" >nul
if errorlevel 1 (echo ERROR: FPS executable version mismatch. & exit /b 1)
rem Remove all previous A/B results so stale evidence cannot be reused.
for %%F in (fps_cache_baseline.csv fps_cache_enabled.csv fps_cache_baseline.log fps_cache_enabled.log fps_cache_comparison.json) do if exist "reports\%%F" del /q "reports\%%F"
rem Disable inherited diagnostic modes for both runs; only the cache toggle differs.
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
pushd "dist\RetroFPS"
echo [1/2] Baseline: cached wall arrays disabled, fixed seed 18484, 30 seconds.
set "RETRO_FPS_CACHED_WALL_ARRAYS="
if exist "retro_fps_sector_fps.csv" del /q "retro_fps_sector_fps.csv"
if exist "retro_fps_sector_fps.csv" (popd & echo ERROR: Cannot remove previous raw benchmark CSV. & exit /b 1)
"%EXE%" --seed 18484 --benchmark-seconds 30 > "%CD%\..\..\reports\fps_cache_baseline.log" 2>&1
if errorlevel 1 (popd & echo ERROR: Baseline benchmark failed. & exit /b 1)
if not exist "retro_fps_sector_fps.csv" (popd & echo ERROR: Baseline CSV missing. & exit /b 1)
copy /Y "retro_fps_sector_fps.csv" "..\..\reports\fps_cache_baseline.csv" >nul
if errorlevel 1 (popd & echo ERROR: Could not save baseline CSV. & exit /b 1)
echo [2/2] Candidate: cached wall arrays enabled, same seed and duration.
set "RETRO_FPS_CACHED_WALL_ARRAYS=1"
if exist "retro_fps_sector_fps.csv" del /q "retro_fps_sector_fps.csv"
if exist "retro_fps_sector_fps.csv" (popd & echo ERROR: Cannot remove previous raw benchmark CSV. & exit /b 1)
"%EXE%" --seed 18484 --benchmark-seconds 30 > "%CD%\..\..\reports\fps_cache_enabled.log" 2>&1
if errorlevel 1 (popd & echo ERROR: Cached benchmark failed. & exit /b 1)
if not exist "retro_fps_sector_fps.csv" (popd & echo ERROR: Cached CSV missing. & exit /b 1)
copy /Y "retro_fps_sector_fps.csv" "..\..\reports\fps_cache_enabled.csv" >nul
if errorlevel 1 (popd & echo ERROR: Could not save cached CSV. & exit /b 1)
popd
python "tools\compare_fps_wall_cache.py" "reports\fps_cache_baseline.csv" "reports\fps_cache_enabled.csv" "reports\fps_cache_baseline.log" "reports\fps_cache_enabled.log" --json-output "reports\fps_cache_comparison.json"
if errorlevel 1 (echo ERROR: A/B comparison failed. & exit /b 1)
echo.
echo PASS: Same-seed wall-cache A/B benchmark complete.
echo Results: reports\fps_cache_comparison.json
echo Keep the cache opt-in until separate visual and gameplay regression tests pass.
exit /b 0
