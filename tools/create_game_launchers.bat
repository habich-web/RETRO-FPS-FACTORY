@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "ROOT=%~1"
if not defined ROOT set "ROOT=%~dp0..\"
for %%I in ("%ROOT%\.") do set "ROOT=%%~fI"
rem Never pass a trailing backslash before a closing quote to PowerShell.
rem Windows argument parsing may interpret it as an escaped quote.
set "LOG=%ROOT%\shortcut_log.txt"
>"%LOG%" echo Shortcut setup started: %DATE% %TIME%
rem Always generate fallback CMD launchers, even when compilation failed.
>"%ROOT%\Play Retro FPS.cmd" echo @echo off
>>"%ROOT%\Play Retro FPS.cmd" echo call "%%~dp0tools\launch_game.cmd" normal
>"%ROOT%\Play Retro FPS - No Audio.cmd" echo @echo off
>>"%ROOT%\Play Retro FPS - No Audio.cmd" echo call "%%~dp0tools\launch_game.cmd" noaudio
>>"%LOG%" echo INFO: Both CMD launchers created in project root.
set "GAME_EXE="
set "FIND_LOG=%TEMP%\rff_find_%RANDOM%_%RANDOM%.txt"
powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "%ROOT%\tools\find_game_executable.ps1" -ProjectRoot "%ROOT%" >"%FIND_LOG%" 2>&1
set "FIND_RESULT=%ERRORLEVEL%"
if not "%FIND_RESULT%"=="0" (
  type "%FIND_LOG%" >>"%LOG%"
  >>"%LOG%" echo ERROR: Executable discovery failed; check the PowerShell error above. Build may have succeeded. CMD launchers remain available.
  del /q "%FIND_LOG%" >nul 2>nul
  exit /b 1
)
for /f "usebackq delims=" %%E in ("%FIND_LOG%") do if not defined GAME_EXE set "GAME_EXE=%%E"
del /q "%FIND_LOG%" >nul 2>nul
if not defined GAME_EXE exit /b 1
if not exist "%GAME_EXE%" (
 >>"%LOG%" echo ERROR: Detected executable does not exist: %GAME_EXE%
 exit /b 1
)
>>"%LOG%" echo INFO: Game executable: %GAME_EXE%
powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "%ROOT%\tools\create_game_shortcuts.ps1" -ProjectRoot "%ROOT%" -GameExe "%GAME_EXE%" >>"%LOG%" 2>&1
if errorlevel 1 (
  >>"%LOG%" echo WARNING: LNK creation failed; CMD launchers remain available.
  exit /b 1
)
>>"%LOG%" echo INFO: Both Windows shortcuts created.
exit /b 0
