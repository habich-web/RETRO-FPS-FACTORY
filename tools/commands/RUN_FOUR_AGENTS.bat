@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0..\.."
echo.
echo RETRO FPS FACTORY - FOUR-AGENT DEVELOPER (EXPERIMENTAL)
echo Three coding workers + one quality reviewer. Git worktree isolation.
echo WORKSPACE ISOLATION: unrestricted Codex execution is disabled.
echo Requires a separately configured OS-enforced restricted workspace.
echo Four workers may use quota faster. Keep backups and antivirus enabled.
echo STOP_AGENT.bat requests stop after the current task.
choice /C NY /N /M "Accept these risks and start? [N/Y]: "
if errorlevel 2 goto RUN
exit /b 0
:RUN
call "tools\commands\INSTALL_AUTONOMOUS_PREREQUISITES.bat"
if errorlevel 1 exit /b 1
py -3 tools\codex_login.py
if errorlevel 1 exit /b 1
set "TEMP=%CD%\tools\cache\agent31_tmp"
set "TMP=%TEMP%"
if not exist "%TEMP%" mkdir "%TEMP%"
py -3 -u tools\multi_agent_coordinator.py
exit /b %errorlevel%
