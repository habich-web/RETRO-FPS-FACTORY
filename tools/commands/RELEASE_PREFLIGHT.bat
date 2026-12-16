@echo off
setlocal
cd /d "%~dp0..\.."
where py.exe >nul 2>&1
if not errorlevel 1 (py -3 "tools\verify_release_package.py" & exit /b %errorlevel%)
python "tools\verify_release_package.py"
exit /b %errorlevel%
