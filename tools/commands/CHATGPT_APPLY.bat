@echo off
setlocal
cd /d "%~dp0\..\.."
echo Place the received CHATGPT_UPDATE.zip in this engine root folder.
if not exist "CHATGPT_UPDATE.zip" (
 echo ERROR: CHATGPT_UPDATE.zip not found.
 exit /b 1
)
python "tools\incremental_transfer.py" --apply "CHATGPT_UPDATE.zip"
exit /b %ERRORLEVEL%
