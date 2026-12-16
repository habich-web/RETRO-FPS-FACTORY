@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0..\.."
set "ROOT=%CD%"
set "FACTORY=%ROOT%\dist\RetroFPS\retro_fps_game_factory.exe"
set "RUNTIME=%ROOT%\dist\RetroFPS\retro_fps_sector_demo.exe"
if not exist "%FACTORY%" (echo ERROR: Factory missing. Build using START_HERE.bat option 1. & pause & exit /b 1)
if not exist "%RUNTIME%" (echo ERROR: Sector runtime missing. Build using START_HERE.bat option 1. & pause & exit /b 1)
"%FACTORY%" --out "%ROOT%\dist\generated_games" --runtime "%RUNTIME%" %*
set "RC=%ERRORLEVEL%"
if not "%RC%"=="0" (echo Generation failed with code %RC%. & pause)
exit /b %RC%
