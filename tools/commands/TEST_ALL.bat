@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0..\.."
if not exist logs mkdir logs
if not exist reports mkdir reports
echo Running release quality gate. Each completed check will be reported below.
where py >nul 2>&1
if not errorlevel 1 (
  py -3 -u tools\quality_gate.py
) else (
  where python >nul 2>&1
  if errorlevel 1 (echo ERROR: Python 3 is required for automated tests. & exit /b 91)
  python -u tools\quality_gate.py
)
set "RC=%ERRORLEVEL%"
if "%RC%"=="1" echo QUALITY GATE FAILED. See the latest reports\quality_gate_v*.json and logs.
if "%RC%"=="2" echo QUALITY GATE BLOCKED: automated checks passed, visual release approval outstanding.
exit /b %RC%
