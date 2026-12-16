@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0..\.."
if not exist "reports" mkdir "reports"
if not exist "dist\RetroFPS\retro_fps_sector_demo.exe" call :BUILD_FOR_CAPTURE
if errorlevel 1 exit /b 1
if not exist "dist\RetroFPS\retro_fps_sector_demo.exe" (
 echo ERROR: Automatic build returned without the required executable.
 exit /b 1
)
if exist "reports\UPLOAD_TO_CHATGPT_AB.zip" del /q "reports\UPLOAD_TO_CHATGPT_AB.zip"
if exist "reports\architecture_ab_normal.zip" del /q "reports\architecture_ab_normal.zip"
if exist "reports\architecture_ab_hidden.zip" del /q "reports\architecture_ab_hidden.zip"
echo =========================================================
echo   AUTOMATIC ARCHITECTURE A/B: 1/2 NORMAL
 echo =========================================================
set "RETRO_FPS_HIDE_ASSEMBLIES="
call "tools\commands\TEST_CATHEDRAL.bat"
if errorlevel 1 (echo ERROR: Normal capture failed. & exit /b 2)
if not exist "reports\UPLOAD_TO_CHATGPT.zip" (echo ERROR: Normal upload package missing. & exit /b 3)
copy /Y "reports\UPLOAD_TO_CHATGPT.zip" "reports\architecture_ab_normal.zip" >nul
if errorlevel 1 exit /b 4
echo =========================================================
echo   AUTOMATIC ARCHITECTURE A/B: 2/2 HIDDEN
 echo =========================================================
set "RETRO_FPS_HIDE_ASSEMBLIES=1"
call "tools\commands\TEST_CATHEDRAL.bat"
set "HIDDEN_RC=%ERRORLEVEL%"
set "RETRO_FPS_HIDE_ASSEMBLIES="
if not "%HIDDEN_RC%"=="0" (echo ERROR: Hidden capture failed. Normal ZIP preserved. & exit /b 5)
if not exist "reports\UPLOAD_TO_CHATGPT.zip" (echo ERROR: Hidden upload package missing. & exit /b 6)
copy /Y "reports\UPLOAD_TO_CHATGPT.zip" "reports\architecture_ab_hidden.zip" >nul
if errorlevel 1 exit /b 7
py -3 "tools\package_architecture_ab.py" --reports "reports"
if errorlevel 1 (echo ERROR: A/B packaging failed. & exit /b 8)
echo.
echo =========================================================
echo   UPLOAD THIS ONE FILE TO CHATGPT:
echo   %CD%\reports\UPLOAD_TO_CHATGPT_AB.zip
echo =========================================================
exit /b 0

:BUILD_FOR_CAPTURE
echo No executable found. Building automatically first...
call "tools\commands\BUILD_ONLY.bat"
set "AB_BUILD_RC=%ERRORLEVEL%"
if "%AB_BUILD_RC%"=="0" exit /b 0
if "%AB_BUILD_RC%"=="2" (
 echo INFO: Compilation and automated tests passed; visual release approval is pending.
 echo INFO: Continuing A/B captures to collect the missing visual evidence.
 exit /b 0
)
echo ERROR: Automatic build or mandatory checks failed, exit code %AB_BUILD_RC%.
exit /b 1
