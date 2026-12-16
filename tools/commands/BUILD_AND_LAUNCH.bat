@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0..\.."
if not exist logs mkdir logs
echo.
echo [1/3] Starting MSVC build. Compiler progress will appear below.
echo       Detailed diagnostics: reports\build_diagnostics_v09499.txt
if not exist "tools\build_msvc_cmd.bat" (echo ERROR: Missing tools\build_msvc_cmd.bat. Re-extract the complete ENGINE ZIP. & exit /b 90)
py -3 "tools\build_timing.py" start build --root .
call "tools\build_msvc_cmd.bat"
set "BUILD_RC=%ERRORLEVEL%"
py -3 "tools\build_timing.py" stop build --exit-code %BUILD_RC% --root .
if not "%BUILD_RC%"=="0" (echo BUILD FAILED with exit code %BUILD_RC%. See reports and logs. & exit /b %BUILD_RC%)
echo.
echo [2/3] Build succeeded. Running automated quality gate; progress is shown below.
py -3 "tools\build_timing.py" start quality_gate --root .
call "tools\commands\TEST_ALL.bat"
set "TEST_RC=%ERRORLEVEL%"
py -3 "tools\build_timing.py" stop quality_gate --exit-code %TEST_RC% --root .
if "%TEST_RC%"=="2" goto DEV_LAUNCH
if not "%TEST_RC%"=="0" (echo RELEASE BLOCKED: automated quality gate failed. Game will not launch. & exit /b 92)
echo.
echo [3/3] Quality gate completed. Launching game.
call "LAUNCH_GAME.bat"
exit /b %ERRORLEVEL%
:DEV_LAUNCH
echo.
echo =========================================================
echo   UNVERIFIED DEVELOPMENT BUILD - VISUAL APPROVAL BLOCKED
echo   Automated tests passed; known visual defects remain open.
echo   This launch is for testing, NOT a verified release.
echo =========================================================
call "LAUNCH_GAME.bat"
exit /b %ERRORLEVEL%
