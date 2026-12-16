@echo off
setlocal
cd /d "%~dp0"
title RETRO FPS FACTORY Agent 3.6.9 - Isolated Development
:menu
cls
echo ============================================================
echo RETRO FPS FACTORY Agent 3.6.9 - ISOLATED FOUR-AGENT SESSION
echo ============================================================
echo Provisioning requires explicit approval. No coding agents run on Windows.
echo Your existing VM and its files are preserved.
echo.
echo 1. Check existing VirtualBox VM and open it
 echo 2. Open guest provisioning instructions
 echo 3. Provision Ubuntu via verified SSH key (requires approval)
 echo 4. ONE-CLICK: Start Ubuntu if needed and sign in to Codex
 echo 5. Run 3 coding agents + independent reviewer in Ubuntu
 echo 6. Exit
 echo.
choice /c 123456 /n /m "Choose [1-6]: "
if errorlevel 6 goto end
if errorlevel 5 goto agents
if errorlevel 4 goto login
if errorlevel 3 goto provision
if errorlevel 2 goto guide
if errorlevel 1 goto vm
:vm
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\vm\OPEN_EXISTING_VM.ps1"
if errorlevel 1 echo VM check or launch failed. No agents started.
pause
goto menu
:guide
start "" notepad.exe "%~dp0tools\vm\GUEST_SETUP_GUIDE.md"
goto menu
:provision
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\vm\PROVISION_OVER_SSH.ps1"
pause
goto menu
:login
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\vm\ONE_CLICK_CODEX.ps1"
if errorlevel 1 echo Codex sign-in did not complete. Review the error above.
pause
goto menu
:agents
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\vm\RUN_FOUR_AGENTS.ps1"
if errorlevel 1 echo Agent session failed. Existing Windows source was not replaced.
pause
goto menu
:end
endlocal
