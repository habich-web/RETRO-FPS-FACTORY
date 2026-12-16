@echo off
setlocal
cd /d "%~dp0\..\.."
if not exist "reports\chatgpt_sync\baseline.json" (
 echo First run: initializing the local baseline. No upload ZIP yet.
 python "tools\incremental_transfer.py" --init
 exit /b %ERRORLEVEL%
)
if not exist "reports\chatgpt_sync\outgoing" mkdir "reports\chatgpt_sync\outgoing"
python "tools\incremental_transfer.py" --export "reports\chatgpt_sync\outgoing\CHATGPT_SOURCE_DELTA.zip"
exit /b %ERRORLEVEL%
