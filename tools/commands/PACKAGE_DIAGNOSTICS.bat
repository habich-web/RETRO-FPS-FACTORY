@echo off
cd /d "%~dp0..\.."
py -3 "tools\package_cathedral_reports.py" --reports "reports" --output "reports\UPLOAD_TO_CHATGPT.zip"
exit /b %ERRORLEVEL%
