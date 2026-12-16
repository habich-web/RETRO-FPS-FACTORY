@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0.."
set "ROOT=%CD%"
if not exist "%ROOT%\reports" mkdir "%ROOT%\reports"
if not exist "%ROOT%\logs" mkdir "%ROOT%\logs"
set "DIAG=%ROOT%\reports\build_diagnostics_v09499.txt"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VSROOT="
set "CMAKE_EXE="
set "PYTHON_EXE="
set "PYTHON_ARG="
set "BUILD=%ROOT%\tools\cache\build_msvc_nmake"
set "DIST=%ROOT%\dist\RetroFPS"
set "EXE=%DIST%\retro_fps.exe"
echo Checking compatible Visual Studio C++ toolchains (2022 or newer).
rem Capture vswhere output to a quoted file, avoiding CMD FOR /F command-quote parsing.
set "VSWHERE_RESULT=%TEMP%\rff_vswhere_%RANDOM%_%RANDOM%.txt"
if exist "%VSWHERE%" (
  "%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%VSWHERE_RESULT%" 2>nul
  if exist "%VSWHERE_RESULT%" for /f "usebackq delims=" %%V in ("%VSWHERE_RESULT%") do if not defined VSROOT set "VSROOT=%%V"
)
if exist "%VSWHERE_RESULT%" del /q "%VSWHERE_RESULT%" >nul 2>&1
if not defined VSROOT (
 echo ERROR: Compatible MSVC compiler not found. Run INSTALL_BUILD_TOOLS.bat, then BUILD_ONLY.bat.
 exit /b 11
)
echo Visual Studio: %VSROOT%
>>"%DIAG%" echo Visual Studio: %VSROOT%
if exist "%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" set "CMAKE_EXE=%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if not defined CMAKE_EXE for /f "delims=" %%C in ('where cmake.exe 2^>nul') do if not defined CMAKE_EXE set "CMAKE_EXE=%%C"
if not defined CMAKE_EXE (
 echo ERROR: CMake not found. Install the CMake component with Visual Studio Build Tools.
 exit /b 13
)
if exist "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" (
 call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
 if errorlevel 1 (echo ERROR: vcvars64 initialization failed.& exit /b 14)
) else (echo ERROR: vcvars64.bat not found.& exit /b 14)
where cl.exe >nul 2>&1 || (echo ERROR: cl.exe unavailable after vcvars64.& exit /b 15)
where link.exe >nul 2>&1 || (echo ERROR: link.exe unavailable after vcvars64.& exit /b 16)
rem Execute CPU architecture probes after initializing the native compiler.
where py.exe >nul 2>&1
if not errorlevel 1 (
 py -3 "%ROOT%\tools\architectural_integrity_gate.py"
) else (
 where python.exe >nul 2>&1 || (echo ERROR: Python 3 required for integrity preflight.& exit /b 17)
 python "%ROOT%\tools\architectural_integrity_gate.py"
)
if errorlevel 1 (echo ERROR: Architectural integrity gate failed. See reports\architectural_integrity_v2500.json.& exit /b 18)
where py.exe >nul 2>&1 && (set "PYTHON_EXE=py.exe"& set "PYTHON_ARG=-3")
if not defined PYTHON_EXE where python.exe >nul 2>&1 && set "PYTHON_EXE=python.exe"
if not defined PYTHON_EXE (echo ERROR: Python 3 is required for game generation and tests.& exit /b 17)
>>"%DIAG%" echo CMake: %CMAKE_EXE%
>>"%DIAG%" echo Python launcher: %PYTHON_EXE% %PYTHON_ARG%
for /f "delims=" %%C in ('where cl.exe 2^>nul') do if not defined CL_PATH set "CL_PATH=%%C"
for /f "delims=" %%C in ('where link.exe 2^>nul') do if not defined LINK_PATH set "LINK_PATH=%%C"
>>"%DIAG%" echo Compiler: %CL_PATH%
>>"%DIAG%" echo Linker: %LINK_PATH%
if defined LINK_PATH call :hash "%LINK_PATH%" "Linker SHA256"
rem v2.57.4: shared SDL3 SDK survives extraction of new release folders.
set "RFF_SHARED_ROOT=%LOCALAPPDATA%\RetroFPSFactory\build-cache"
if defined RFF_SHARED_CACHE_ROOT set "RFF_SHARED_ROOT=%RFF_SHARED_CACHE_ROOT%"
if not exist "%RFF_SHARED_ROOT%" mkdir "%RFF_SHARED_ROOT%"
set "RFF_SDL_PREFIX_FILE=%ROOT%\tools\cache\shared_sdl3_prefix.txt"
if exist "%BUILD%\CMakeCache.txt" goto configured
set "RFF_GENERATOR=NMake Makefiles"
set "CMAKE_MAKE_PROGRAM=nmake"
set "RFF_NINJA="
for /f "delims=" %%N in ('where ninja.exe 2^>nul') do if not defined RFF_NINJA set "RFF_NINJA=%%N"
if not defined RFF_NINJA if exist "%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe" set "RFF_NINJA=%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
if defined RFF_NINJA (
 set "RFF_GENERATOR=Ninja"
 set "CMAKE_MAKE_PROGRAM=%RFF_NINJA%"
)
echo First build generator: %RFF_GENERATOR%

 echo Preparing shared SDL3 SDK for this MSVC toolchain...
 "%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\shared_sdl3.py" --cmake "%CMAKE_EXE%" --generator "%RFF_GENERATOR%" --make-program "%CMAKE_MAKE_PROGRAM%" --toolchain "%VSROOT%|%VCToolsVersion%" --root "%RFF_SHARED_ROOT%" --output "%RFF_SDL_PREFIX_FILE%"
 if errorlevel 1 (echo ERROR: Shared SDL3 preparation failed; refusing unverified dependency.& exit /b 20)
 set /p "RFF_SDL_PREFIX="<"%RFF_SDL_PREFIX_FILE%"
 echo Configuring CMake project using verified shared SDL3...
 "%CMAKE_EXE%" -S "%ROOT%" -B "%BUILD%" -G "%RFF_GENERATOR%" -DCMAKE_MAKE_PROGRAM="%CMAKE_MAKE_PROGRAM%" -DCMAKE_BUILD_TYPE=Release -DRFF_FETCH_SDL3=OFF -DRFF_SDL3_PREFIX="%RFF_SDL_PREFIX%" -DBUILD_TESTING=ON
 if errorlevel 1 (echo ERROR: CMake configuration failed.& exit /b 21)
:configured
rem v2.59.177: Avoid a redundant CMake configure on every incremental build.
rem CMake/Ninja automatically regenerate if CMakeLists or dependencies change.
rem Existing cache is reused; the initial configure above still enables BUILD_TESTING.
if not exist "%BUILD%\CMakeCache.txt" (echo ERROR: Build cache missing after configure.& exit /b 21)
 echo Building changed engine files only; SDL3 comes from the shared verified SDK.
rem Build both installed executables; CMake install requires both targets.
"%CMAKE_EXE%" --build "%BUILD%" --config Release --target retro_fps retro_fps_sector_demo retro_fps_game_factory sector_factory_tests sector_v0130_tests sector_procedural_smoke_tests sector_game_tests sector_controls_tests sector_v0108_tests sector_v0109_tests sector_v0110_tests --parallel
if errorlevel 1 (echo ERROR: Game or sector-demo compilation failed; see compiler diagnostics.& exit /b 22)
if exist "%BUILD%\sector_procedural_smoke_tests.exe" ("%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\incremental_test.py" "%BUILD%\sector_procedural_smoke_tests.exe") else ("%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\incremental_test.py" "%BUILD%\Release\sector_procedural_smoke_tests.exe")
if errorlevel 1 (echo ERROR: Sector geometry regression failed.& exit /b 33)
if exist "%BUILD%\sector_game_tests.exe" ("%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\incremental_test.py" "%BUILD%\sector_game_tests.exe") else ("%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\incremental_test.py" "%BUILD%\Release\sector_game_tests.exe")
if errorlevel 1 (echo ERROR: Sector gameplay regression failed.& exit /b 34)
if exist "%BUILD%\sector_controls_tests.exe" ("%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\incremental_test.py" "%BUILD%\sector_controls_tests.exe") else ("%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\incremental_test.py" "%BUILD%\Release\sector_controls_tests.exe")
if errorlevel 1 (echo ERROR: Sector input mapping regression failed.& exit /b 35)
rem v2.59.178: sector_v0108_tests compiled in the consolidated build above.
if errorlevel 1 (echo ERROR: v0.10.8 regression build failed.& exit /b 36)
if exist "%BUILD%\sector_v0108_tests.exe" ("%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\incremental_test.py" "%BUILD%\sector_v0108_tests.exe") else ("%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\incremental_test.py" "%BUILD%\Release\sector_v0108_tests.exe")
if errorlevel 1 (echo ERROR: v0.10.8 control and door regression failed.& exit /b 37)
rem v2.59.178: sector_v0109_tests compiled in the consolidated build above.
if errorlevel 1 (echo ERROR: v0.10.9 regression build failed.& exit /b 38)
if exist "%BUILD%\sector_v0109_tests.exe" ("%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\incremental_test.py" "%BUILD%\sector_v0109_tests.exe") else ("%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\incremental_test.py" "%BUILD%\Release\sector_v0109_tests.exe")
if errorlevel 1 (echo ERROR: v0.10.9 navigation, door and controls regression failed.& exit /b 39)
if exist "%BUILD%\sector_factory_tests.exe" ("%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\incremental_test.py" "%BUILD%\sector_factory_tests.exe") else ("%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\incremental_test.py" "%BUILD%\Release\sector_factory_tests.exe")
if errorlevel 1 (echo ERROR: v0.12.0 factory regression failed.& exit /b 41)
if exist "%BUILD%\sector_v0130_tests.exe" ("%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\incremental_test.py" "%BUILD%\sector_v0130_tests.exe") else ("%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\incremental_test.py" "%BUILD%\Release\sector_v0130_tests.exe")
if errorlevel 1 (echo ERROR: v0.13.0 package tests failed.& exit /b 42)
"%CMAKE_EXE%" --install "%BUILD%" --config Release --prefix "%DIST%"
if errorlevel 1 (echo ERROR: CMake installation failed.& exit /b 23)
rem Required generator must be present before invoking Python.
if not exist "%ROOT%\generator\build_game.py" (echo ERROR: Missing generator\build_game.py. Re-extract complete ENGINE ZIP.& exit /b 24)
rem Historical Python contract tests refer to retired bootstrap scripts. Run independently via TEST_ALL.bat; they do not block game generation.
"%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\generator\build_game.py" --out "%DIST%"
if errorlevel 1 (echo ERROR: Game generation failed.& exit /b 25)
if not exist "%EXE%" (echo ERROR: Game executable missing after build; check antivirus quarantine.& exit /b 26)
if not exist "%DIST%\retro_fps_sector_demo.exe" (echo ERROR: Sector executable missing after install.& exit /b 30)
for %%S in (enemy_sheet.bmp weapon_sheet.bmp) do if not exist "%DIST%\assets\generated\%%S" (echo ERROR: Generated sprite %%S missing from distribution.& exit /b 28)
if not exist "%DIST%\SDL3.dll" (
 for /r "%BUILD%" %%D in (SDL3.dll) do if not exist "%DIST%\SDL3.dll" copy /y "%%~fD" "%DIST%\SDL3.dll" >nul
)
rem The build cache is internal; only dist\RetroFPS is a user-facing output.
rem Also stage runtime and generated sprites next to the development executable.
if exist "%DIST%\SDL3.dll" copy /y "%DIST%\SDL3.dll" "%BUILD%\SDL3.dll" >nul
if exist "%DIST%\assets\generated\enemy_sheet.bmp" (
 if not exist "%BUILD%\assets\generated" mkdir "%BUILD%\assets\generated"
 xcopy /y /q "%DIST%\assets\generated\*" "%BUILD%\assets\generated\" >nul
)
if not exist "%DIST%\SDL3.dll" (echo ERROR: SDL3.dll missing; refusing incomplete runtime.& exit /b 27)
rem Record the exact executable bytes using Python SHA256, not localized certutil output.
"%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\artifact_hash.py" write "%EXE%" "%DIST%\build_artifact_sha256.txt"
if errorlevel 1 (echo ERROR: Could not hash game executable.& exit /b 29)
"%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\artifact_hash.py" write "%DIST%\retro_fps_sector_demo.exe" "%DIST%\sector_demo_sha256.txt"
if errorlevel 1 (echo ERROR: Could not record executable SHA256.& exit /b 29)
rem Mandatory v0.11.0 procedural generator regression before successful build.
rem v2.59.178: sector_v0110_tests compiled in the consolidated build above.
if errorlevel 1 (echo ERROR: v0.11.0 test compilation failed.& exit /b 41)
if exist "%BUILD%\sector_v0110_tests.exe" ("%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\incremental_test.py" "%BUILD%\sector_v0110_tests.exe") else ("%PYTHON_EXE%" %PYTHON_ARG% "%ROOT%\tools\incremental_test.py" "%BUILD%\Release\sector_v0110_tests.exe")
if errorlevel 1 (echo ERROR: v0.11.0 procedural tests failed.& exit /b 42)
rem Fast build intentionally skips optional C++ test executables.
rem Run TEST_ALL.bat when a complete C++ regression build is desired.
echo SUCCESS: Build finished. Game NOT launched.
exit /b 0
:hash
if not exist "%~1" exit /b 1
>>"%DIAG%" echo %~2 for %~1:
certutil -hashfile "%~1" SHA256 >>"%DIAG%" 2>&1
exit /b %ERRORLEVEL%
REM v0.11.0 generator acceptance tests (also run manually with CTest).
