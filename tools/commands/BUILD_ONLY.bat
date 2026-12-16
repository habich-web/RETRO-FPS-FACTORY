@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0..\.."
if not exist logs mkdir logs
if not exist reports mkdir reports
echo [1/2] Building Retro FPS Factory. Live compiler output follows.
if not exist "tools\build_msvc_cmd.bat" (echo ERROR: Missing tools\build_msvc_cmd.bat. Re-extract the complete ENGINE ZIP. & exit /b 90)
py -3 "tools\build_timing.py" start build --root .
call "tools\build_msvc_cmd.bat"
set "RESULT=%ERRORLEVEL%"
py -3 "tools\build_timing.py" stop build --exit-code %RESULT% --root .
if not "%RESULT%"=="0" (
 echo BUILD FAILED, exit code %RESULT%. See reports and logs.
 exit /b %RESULT%
)
echo [2/2] Build succeeded. Running automated quality gate.
py -3 "tools\build_timing.py" start quality_gate --root .
call "tools\commands\TEST_ALL.bat"
set "RESULT=%ERRORLEVEL%"
py -3 "tools\build_timing.py" stop quality_gate --exit-code %RESULT% --root .
if not "%RESULT%"=="0" echo BUILD COMPLETED BUT QUALITY GATE DID NOT PASS.
exit /b %RESULT%
