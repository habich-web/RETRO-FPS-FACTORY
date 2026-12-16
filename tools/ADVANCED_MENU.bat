@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0"
if not exist "logs" mkdir "logs"
if not exist "reports" mkdir "reports"
:MENU
cls
echo =========================================================
for /f "usebackq delims=" %%V in ("VERSION") do set "RFF_MENU_VERSION=%%V"
echo   RETRO FPS FACTORY v%RFF_MENU_VERSION% - START HERE
 echo =========================================================
echo   1. Build and launch latest game
 echo   2. Generate a NEW procedural game
 echo   3. Build only
 echo   4. Launch existing compiled game
 echo   5. Run automated tests
 echo   6. Cathedral visual test
 echo   7. Explore cathedral interactively
 echo   8. Fast developer checks (not release approval)
 echo   9. One-click build + tests + cathedral evidence
 echo   A. Automatic Gothic architecture A/B comparison (one upload ZIP)
 echo   B. Quick automatic cathedral screenshot (one BMP)
 echo   C. Benchmark actual gameplay FPS (30 seconds)
echo   D. Local autonomous development (Codex CLI)
echo   E. Create incremental ChatGPT source ZIP
echo   F. Apply incremental ChatGPT source ZIP
echo   G. Create compact complete source ZIP
echo   0. Exit
 echo.
choice /C 1234567890ABCDEFG /N /M "Choose an option [1-9,0,A,B,C,D,E,F,G]: "
if errorlevel 17 goto LEANZIP
if errorlevel 16 goto APPLYDELTA
if errorlevel 15 goto EXPORTDELTA
if errorlevel 14 goto AUTODEV
if errorlevel 13 goto FPSBENCH
if errorlevel 12 goto QUICKSHOT
if errorlevel 11 goto ARCHAB
if errorlevel 10 exit /b 0
if errorlevel 9 goto ONECLICK
if errorlevel 8 goto FASTDEV
if errorlevel 7 goto EXPLORE
if errorlevel 6 goto CATHEDRAL
if errorlevel 5 goto TEST
if errorlevel 4 goto LAUNCH
if errorlevel 3 goto BUILD
if errorlevel 2 goto GENERATE
if errorlevel 1 goto BUILDLAUNCH
goto MENU
:LEANZIP
python "tools\package_lean_source.py"
goto RESULT
:EXPORTDELTA
call "tools\commands\CHATGPT_EXPORT.bat"
goto RESULT
:APPLYDELTA
call "tools\commands\CHATGPT_APPLY.bat"
goto RESULT
:AUTODEV
call "tools\commands\AUTONOMOUS_DEVELOPMENT.bat"
goto RESULT
:FPSBENCH
call "tools\commands\BENCHMARK_FPS.bat"
goto RESULT
:QUICKSHOT
call "tools\commands\QUICK_CATHEDRAL_SCREENSHOT.bat"
goto RESULT
:ARCHAB
call "tools\commands\AUTO_ARCHITECTURE_AB.bat"
goto RESULT
:ONECLICK
call "tools\commands\ONE_CLICK_RELEASE_TEST.bat"
goto RESULT
:FASTDEV
call "tools\commands\FAST_DEV.bat"
goto RESULT
:EXPLORE
call "tools\commands\EXPLORE_CATHEDRAL.bat"
goto RESULT
:CATHEDRAL
call "tools\commands\TEST_CATHEDRAL.bat"
goto RESULT
:BUILDLAUNCH
call "tools\commands\BUILD_AND_LAUNCH.bat"
goto RESULT
:GENERATE
call "tools\commands\GENERATE_NEW_GAME.bat"
goto RESULT
:BUILD
call "tools\commands\BUILD_ONLY.bat"
goto RESULT
:LAUNCH
call "LAUNCH_GAME.bat"
goto RESULT
:TEST
call "tools\commands\TEST_ALL.bat"
goto RESULT
:RESULT
set "LAST_EXIT=%ERRORLEVEL%"
echo.
if not "%LAST_EXIT%"=="0" echo Action failed with exit code %LAST_EXIT%. Check logs and reports.
if "%LAST_EXIT%"=="0" echo Action completed successfully.
pause
goto MENU
