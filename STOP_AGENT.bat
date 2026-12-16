@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0"
if not exist "reports\autonomous_development" mkdir "reports\autonomous_development"
echo Stop requested by user.>"reports\autonomous_development\STOP"
echo.
echo Stop requested. The agent will finish its current verification cycle,
echo then stop. Do not close the running agent window until it reports stopped.
echo Your verified work will be retained for the next resume.
pause
