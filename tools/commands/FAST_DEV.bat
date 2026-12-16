@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0..\.."
echo Running fast development checks (NOT the release gate).
where py >nul 2>&1
if not errorlevel 1 (py -3 -u tools\fast_dev.py --group auto) else (python -u tools\fast_dev.py --group auto)
exit /b %ERRORLEVEL%
