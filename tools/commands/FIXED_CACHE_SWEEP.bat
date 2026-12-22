@echo off
setlocal
cd /d "%~dp0\..\.." || exit /b 1
python "tools\fixed_cache_sweep.py"
if errorlevel 1 (
  echo Fixed camera comparison failed. No new measurement accepted.
  pause
  exit /b 1
)
echo See reports\fixed_cache_sweep.json
pause
