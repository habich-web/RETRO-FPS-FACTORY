@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0..\.."
if not exist reports mkdir reports
if not exist logs mkdir logs
echo =========================================================
echo  ONE-CLICK FAST BUILD + FOCUSED TESTS + EVIDENCE
echo =========================================================
rem Avoid packaging stale reports from a previous version.
for %%F in (reports\quality_gate_v2_59_*.json) do if exist "%%F" del /q "%%F"
rem Build natively once; BUILD_ONLY would also run the 95-check full gate.
py -3 "tools\build_timing.py" start build --root .
rem Always capture native compiler stdout and stderr, even if the user closes the window.
call "tools\build_msvc_cmd.bat" > "reports\native_build_output.txt" 2>&1
set "NATIVE_RC=%ERRORLEVEL%"
if not "%NATIVE_RC%"=="0" (
 echo Native build failed with exit code %NATIVE_RC%.
 echo Compiler output is stored in reports\native_build_output.txt and in the upload ZIP.
 powershell -NoProfile -Command "Get-Content -LiteralPath 'reports\native_build_output.txt' -Tail 35" 2>nul
) else (
 echo Native build completed. Full compiler output saved to reports\native_build_output.txt.
)

rem Preserve native build result; PowerShell error-tail display must not overwrite it.
py -3 "tools\build_timing.py" stop build --exit-code %NATIVE_RC% --root .
if not "%NATIVE_RC%"=="0" (
 echo ERROR: Native build failed. Collecting available diagnostics.
 call "tools\commands\PACKAGE_DIAGNOSTICS.bat"
 exit /b %NATIVE_RC%
)
echo Running focused development checks, not full release approval...
py -3 "tools\build_timing.py" start focused_checks --root .
call "tools\commands\FAST_DEV.bat"
set "FAST_RC=%ERRORLEVEL%"
py -3 "tools\build_timing.py" stop focused_checks --exit-code %FAST_RC% --root .
if not "%FAST_RC%"=="0" echo WARNING: Focused checks failed; screenshots will still be captured.

set "BUILD_RC=%FAST_RC%"
rem Summarize recorded timings without a second Windows build.
py -3 "tools\build_phase_summary.py" .
if not exist "dist\RetroFPS\retro_fps_sector_demo.exe" (
 echo ERROR: No compiled executable. Creating diagnostic package anyway.
 call "tools\commands\PACKAGE_DIAGNOSTICS.bat"
 exit /b 1
)
rem Reject stale executable if compilation failed or the identity is from an older release.
"dist\RetroFPS\retro_fps_sector_demo.exe" --version > "reports\one_click_executable_identity.txt"
for /f "usebackq delims=" %%V in ("VERSION") do set "EXPECTED_VERSION=%%V"
findstr /X /C:"RETRO FPS FACTORY %EXPECTED_VERSION%" "reports\one_click_executable_identity.txt" >nul
if errorlevel 1 (
 echo ERROR: Executable identity mismatch. Refusing stale screenshot capture.
 echo Expected RETRO FPS FACTORY %EXPECTED_VERSION%; actual identity follows:
 type "reports\one_click_executable_identity.txt"
 call "tools\commands\PACKAGE_DIAGNOSTICS.bat"
 exit /b 1
)
rem Focused checks do not grant full release or visual approval.
rem The cathedral capture must still run and must not conceal build/test failures.
call "tools\commands\TEST_CATHEDRAL.bat"
set "CAPTURE_RC=%ERRORLEVEL%"
echo.
echo =================== ONE-CLICK SUMMARY ===================
echo Native build + focused checks return code: %BUILD_RC%
echo Cathedral capture return code: %CAPTURE_RC%
echo Upload ONLY: reports\UPLOAD_TO_CHATGPT.zip
echo =========================================================
if not "%CAPTURE_RC%"=="0" (
 echo WARNING: Cathedral capture failed; packaging all available diagnostics.
 call "tools\commands\PACKAGE_DIAGNOSTICS.bat"
 exit /b %CAPTURE_RC%
)

if not "%BUILD_RC%"=="0" exit /b %BUILD_RC%
exit /b 0
