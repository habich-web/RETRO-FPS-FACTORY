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
rem Delete old results BEFORE the run: stale FPS evidence is never acceptable.
if exist "reports\retro_fps_sector_fps.csv" del /q "reports\retro_fps_sector_fps.csv"
if exist "dist\RetroFPS\retro_fps_sector_fps.csv" del /q "dist\RetroFPS\retro_fps_sector_fps.csv"
rem A performance benchmark must measure normal gameplay, not diagnostic tracing.
rem Clear inherited audit/isolation switches for this process only; manual audit tools remain available.
set "RETRO_FPS_PORTAL_AUDIT="
set "RETRO_FPS_PORTAL_STEP_AUDIT="
set "RETRO_FPS_PRIMITIVE_AUDIT="
set "RETRO_FPS_WALL_AUDIT="
set "RETRO_FPS_ISOLATE_PASS="
set "RETRO_FPS_CEILING_ROOM="
set "RETRO_FPS_BENCHMARK=1"
echo Diagnostic audit and render-isolation overrides disabled for this benchmark.
echo Running unattended, fixed-seed, 30-second benchmark on the actual game...
pushd "dist\RetroFPS"
"%EXE%" --seed 18484 --benchmark-seconds 30 > "%CD%\..\..\reports\fps_benchmark_stdout.log" 2>&1
set "BENCH_RC=%ERRORLEVEL%"
if not "%BENCH_RC%"=="0" (popd & echo ERROR: Benchmark game exited with code %BENCH_RC%. & exit /b 1)
if not exist "retro_fps_sector_fps.csv" (popd & echo ERROR: Benchmark did not produce FPS CSV. & exit /b 1)
copy /Y "retro_fps_sector_fps.csv" "..\..\reports\retro_fps_sector_fps.csv" >nul
if errorlevel 1 (popd & echo ERROR: Could not copy benchmark results. & exit /b 1)
popd
rem Preserve the actual OpenGL device, drawable resolution and swap interval in a small handover file.
findstr /B /C:"FPS_BENCHMARK_DEVICE:" /C:"FPS_BENCHMARK_CONTEXT:" "reports\fps_benchmark_stdout.log" > "reports\fps_device_info.txt"
if errorlevel 1 (echo ERROR: Benchmark did not report graphics device context. & exit /b 1)
findstr /C:"FPS_BENCHMARK_DEVICE:" "reports\fps_device_info.txt" >nul
if errorlevel 1 (echo ERROR: Missing GPU/OpenGL device information. & exit /b 1)
findstr /C:"FPS_BENCHMARK_CONTEXT:" "reports\fps_device_info.txt" >nul
if errorlevel 1 (echo ERROR: Missing resolution/VSync context information. & exit /b 1)
python "tools\verify_auto_fps.py" "reports\retro_fps_sector_fps.csv"
if errorlevel 1 (echo ERROR: FPS report verification failed. & exit /b 1)
python "tools\summarize_fps_benchmark.py" "reports\retro_fps_sector_fps.csv" --json-output "reports\fps_summary.json"
if errorlevel 1 (echo ERROR: FPS summary generation failed. & exit /b 1)
echo PASS: Fresh benchmark CSV and summary verified and ready for capture ZIP.
exit /b 0
