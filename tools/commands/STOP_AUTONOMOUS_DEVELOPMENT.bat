@echo off
cd /d "%~dp0..\.."
if not exist "reports\autonomous_development" mkdir "reports\autonomous_development"
echo Stop requested. > "reports\autonomous_development\STOP"
echo The agent will stop after the current cycle. To stop immediately, close its window.
pause
