@echo off
setlocal EnableExtensions DisableDelayedExpansion
for %%I in ("%~dp0..") do set "ROOT=%%~fI"
if not exist "%ROOT%\logs" mkdir "%ROOT%\logs"
set "LOG=%ROOT%\logs\msvc_install_log.txt"
set "DIAG=%ROOT%\logs\msvc_install_diagnostics.txt"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VSINSTALLER=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vs_installer.exe"
set "VSPATH="
>"%LOG%" echo RETRO FPS FACTORY v0.9.52 - compiler setup
>"%DIAG%" echo RETRO FPS FACTORY v0.9.52 - compiler diagnostics
call :probe
if not errorlevel 1 (
 echo MSVC C++ tools already present. No installation needed.
 exit /b 0
)
echo MSVC C++ workload is missing or incomplete.
echo Official Microsoft installation may require administrator approval and several GB.
echo AVG and Windows security settings will not be changed.
choice /c YN /m "Install or repair Microsoft C++ tools"
if errorlevel 2 exit /b 32
rem An existing VS instance must be MODIFIED; winget install cannot add missing components.
if exist "%VSWHERE%" (
 "%VSWHERE%" -latest -products * -property installationPath > "%ROOT%\logs\vs_instances.txt" 2>>"%LOG%"
 for /f "usebackq delims=" %%V in ("%ROOT%\logs\vs_instances.txt") do if not defined VSPATH set "VSPATH=%%V"
)
if defined VSPATH goto modify
if not exist "%VSINSTALLER%" goto winget
rem VS Installer can be present without an installed instance. Let winget install Build Tools.
:winget
where winget.exe >nul 2>&1
if errorlevel 1 (
 echo ERROR: winget unavailable. See %LOG%
 exit /b 31
)
echo Installing official Microsoft Build Tools...
>>"%LOG%" echo winget install BuildTools with VCTools workload
winget.exe install --id Microsoft.VisualStudio.2022.BuildTools --exact --source winget --accept-source-agreements --accept-package-agreements --override "--passive --norestart --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended" >>"%LOG%" 2>&1
set "RC=%ERRORLEVEL%"
>>"%LOG%" echo winget returned %RC%
if not "%RC%"=="0" (
 echo ERROR: Build Tools installation did not complete. See logs\msvc_install_log.txt
 exit /b 33
)
goto verify
:modify
if not exist "%VSINSTALLER%" (
 echo ERROR: Visual Studio Installer missing; cannot modify existing installation.
 exit /b 35
)
echo Existing Visual Studio found: %VSPATH%
echo Adding missing C++ workload using official Visual Studio Installer...
>>"%LOG%" echo Modifying existing instance: %VSPATH%
"%VSINSTALLER%" modify --installPath "%VSPATH%" --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended --passive --norestart >>"%LOG%" 2>&1
set "RC=%ERRORLEVEL%"
>>"%LOG%" echo VS Installer returned %RC%
if not "%RC%"=="0" (
 echo ERROR: C++ workload repair did not complete. See logs\msvc_install_log.txt
 exit /b 36
)
:verify
call :probe
if errorlevel 1 (
 echo ERROR: C++ compiler still not detected. See logs\msvc_install_log.txt
 echo No additional installation attempt will be made automatically.
 exit /b 34
)
echo SUCCESS: Visual Studio C++ workload detected.
exit /b 0
:probe
if not exist "%VSWHERE%" exit /b 1
"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%ROOT%\logs\compiler_probe.txt" 2>>"%LOG%"
for %%F in ("%ROOT%\logs\compiler_probe.txt") do if %%~zF GTR 0 exit /b 0
exit /b 1
