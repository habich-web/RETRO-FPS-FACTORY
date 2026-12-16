@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0..\.."
if /I "%~1"=="--quick" (set "MINUTES=30" & goto CONSENT_RUN)
echo ========================================================
echo  RETRO FPS FACTORY - LOCAL AUTONOMOUS DEVELOPMENT
echo ========================================================
echo  1. 5-minute Windows compatibility session (explicit consent required)
 echo  2. 60-minute session
 echo  3. 90-minute session
 echo  4. 120-minute session
 echo  5. Check prerequisites (no changes)
 echo  6. Install missing prerequisites (guided)
 echo  7. Sign in to Codex (one-time, interactive)
 echo  8. Start 30-minute Windows compatibility session (explicit consent required)
 echo  NOTE: Starting a session automatically checks setup and Codex sign-in.
 echo  0. Return
choice /C 123456780 /N /M "Choose a session: "
if errorlevel 9 exit /b 0
if errorlevel 8 (set "MINUTES=30" & goto CONSENT_RUN)
if errorlevel 7 goto CODEX_LOGIN
if errorlevel 6 goto INSTALL_ONLY
if errorlevel 5 goto CHECK_ONLY
if errorlevel 4 (set "MINUTES=120" & goto RUN)
if errorlevel 3 (set "MINUTES=90" & goto RUN)
if errorlevel 2 (set "MINUTES=60" & goto RUN)
if errorlevel 1 (set "MINUTES=5" & goto CONSENT_RUN)
goto FAILED
:CODEX_LOGIN
call "tools\commands\INSTALL_AUTONOMOUS_PREREQUISITES.bat"
if errorlevel 1 goto SETUP_FAILED
py -3 tools\codex_login.py
set "LOGIN_RESULT=%ERRORLEVEL%"
echo.
if not "%LOGIN_RESULT%"=="0" echo Codex sign-in incomplete. Please try option 7 again.
if "%LOGIN_RESULT%"=="0" echo Codex sign-in verified. You can start option 1.
pause
exit /b %LOGIN_RESULT%
:INSTALL_ONLY
call "tools\commands\INSTALL_AUTONOMOUS_PREREQUISITES.bat"
set "SETUP_RESULT=%ERRORLEVEL%"
echo.
if not "%SETUP_RESULT%"=="0" echo Setup failed with exit code %SETUP_RESULT%. Check logs\autonomous_setup.log.
if "%SETUP_RESULT%"=="0" echo Setup finished. You can now start an autonomous session.
pause
exit /b %SETUP_RESULT%
:CHECK_ONLY
py -3 tools\autonomous_developer.py --dry-run
set "CHECK_RESULT=%ERRORLEVEL%"
echo.
pause
exit /b %CHECK_RESULT%
:FAILED
echo ERROR: Invalid selection.
pause
exit /b 1
:CONSENT_RUN
 echo.
 echo WARNING: Windows Codex reported a read-only sandbox and blocked PowerShell.
 echo This compatibility mode gives Codex unrestricted permissions of your Windows user.
 echo Temporary files and supported caches are redirected into tools\cache\autonomous.
 echo This is NOT an OS sandbox; external writes are still possible.
 echo Git snapshots protect only committed project files, NOT personal files elsewhere.
 echo It cannot enforce the prompt's no-network or project-only restrictions.
 echo Only run this on a trusted PC with a backup. Antivirus stays enabled.
 choice /C NY /N /M "Accept these risks and start the selected session? [N/Y]: "
 if errorlevel 2 (set "ALLOW_UNRESTRICTED=1" & goto RUN)
 exit /b 0
:RUN
call "tools\commands\INSTALL_AUTONOMOUS_PREREQUISITES.bat"
if errorlevel 1 goto SETUP_FAILED
echo Checking Codex sign-in before starting the development session...
py -3 tools\codex_login.py
if errorlevel 1 (
  echo.
  echo ERROR: Codex sign-in was not completed. Development has not started.
  echo You can retry by selecting a session, or use option 7 to sign in separately.
  pause
  exit /b 3
)
if exist "reports\autonomous_development\STOP" del "reports\autonomous_development\STOP"
if "%ALLOW_UNRESTRICTED%"=="1" (
 py -3 -u tools\autonomous_developer.py --minutes %MINUTES% --allow-unrestricted-codex
) else (
 py -3 -u tools\autonomous_developer.py --minutes %MINUTES%
)
echo.
echo Review reports\autonomous_development\SUMMARY.txt and logs.
echo Then run CAPTURE_AND_SEND.bat for FPS and cathedral evidence.
pause
exit /b 0

:SETUP_FAILED
echo.
echo ERROR: Setup did not finish. The agent was NOT started.
echo Read logs\autonomous_setup.log for installer details.
echo This window will remain open until you press a key.
pause
exit /b 1
