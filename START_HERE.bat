@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0"
:MENU
cls
echo ============================================
echo          RETRO FPS FACTORY
echo ============================================
echo.
echo   1. PLAY GAME
echo   2. START / RESUME AI DEVELOPER
echo   3. STOP AI DEVELOPER
echo   4. EXIT
echo.
choice /C 1234 /N /M "Choose 1, 2, 3 or 4: "
if errorlevel 4 exit /b 0
if errorlevel 3 goto STOPAGENT
if errorlevel 2 goto AGENT
if errorlevel 1 goto GAME
goto MENU
:GAME
if exist "dist\RetroFPS\retro_fps_sector_demo.exe" goto LAUNCH_EXISTING
echo Building game for first launch...
call "tools\build_msvc_cmd.bat"
if errorlevel 1 goto DONE
:LAUNCH_EXISTING
call "LAUNCH_GAME.bat"
goto DONE
:AGENT
call "tools\commands\RUN_CONTINUOUS_AGENT.bat"
goto DONE
:STOPAGENT
call "tools\commands\STOP_AUTONOMOUS_DEVELOPMENT.bat"
goto MENU
:DONE
pause
goto MENU
