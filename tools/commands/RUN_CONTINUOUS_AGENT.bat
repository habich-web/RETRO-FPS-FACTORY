@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0..\.."
echo.
echo WARNING: Codex has unrestricted Windows-user permissions.
echo This is NOT an OS sandbox. It can write outside the project.
echo Git backups do NOT protect personal files. Keep antivirus enabled.
echo The agent continues until you request STOP, or an error blocks it.
echo Stop gracefully by running STOP_AGENT.bat in a SECOND window.
echo.
choice /C NY /N /M "Accept these risks and start/resume? [N/Y]: "
if errorlevel 2 goto RUN
exit /b 0
:RUN
call "tools\commands\INSTALL_AUTONOMOUS_PREREQUISITES.bat"
if errorlevel 1 exit /b 1
py -3 tools\codex_login.py
if errorlevel 1 exit /b 1
py -3 -u tools\continuous_agent.py
exit /b %errorlevel%
