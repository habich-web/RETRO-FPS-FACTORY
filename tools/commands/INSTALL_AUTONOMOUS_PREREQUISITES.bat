@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0..\.."
if not exist "logs" mkdir "logs"
echo Setup log: "%CD%\logs\autonomous_setup.log"
echo The setup will check and install Git, Node.js LTS and Codex if missing.
echo Python is already required to run the installer.
echo Installation may prompt for Windows administrator permission.
echo No antivirus changes or automatic reboot.
choice /C YN /N /M "Allow installation of missing development tools? [Y/N]: "
if errorlevel 2 (
 echo Installation declined.
 exit /b 2
)
py -3 -u "tools\agent_setup.py"
set "RESULT=%ERRORLEVEL%"
if not "%RESULT%"=="0" echo ERROR: Setup failed with exit code %RESULT%. Check logs\autonomous_setup.log
if "%RESULT%"=="0" echo SUCCESS: Setup complete.
exit /b %RESULT%
