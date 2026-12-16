@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0"
echo ========================================================
echo  RETRO FPS FACTORY - AUTOMATIC CATHEDRAL CAPTURE
 echo ========================================================
echo [1/4] Building the current source to avoid stale EXE screenshots...
call "tools\build_msvc_cmd.bat"
if errorlevel 1 goto FAIL
echo [2/4] Taking reproducible cathedral screenshots and diagnostics...
call "tools\commands\QUICK_CATHEDRAL_SCREENSHOT.bat"
if errorlevel 1 goto FAIL
echo [3/4] Automatically benchmarking the SAME compiled cathedral game for 30 seconds...
call "tools\commands\AUTO_BENCHMARK_FPS.bat"
if errorlevel 1 goto FAIL
echo [4/4] Packaging screenshots and diagnostics for ChatGPT...
python "tools\package_cathedral_evidence.py"
if errorlevel 1 goto FAIL
echo.
echo FPS: Fresh 30-second automatic gameplay benchmark included in this ZIP.
echo.
echo SUCCESS. SEND THIS FILE TO CHATGPT:
echo   reports\CATHEDRAL_SEND_TO_CHATGPT.zip
echo.
explorer "%CD%\reports"
pause
exit /b 0
:FAIL
echo.
echo CAPTURE FAILED. Do not send old screenshots.
echo Send the error shown above, or the newest log from reports\cathedral_visual.
pause
exit /b 1
