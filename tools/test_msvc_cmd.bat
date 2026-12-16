@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0.."
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" exit /b 11
set "VSROOT="
for /f "usebackq delims=" %%V in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do if not defined VSROOT set "VSROOT=%%V"
if not defined VSROOT exit /b 11
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 14
set "CMAKE_EXE=cmake.exe"
if exist "%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" set "CMAKE_EXE=%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
set "BUILD=tools\cache\build_msvc_nmake"
if not exist "%BUILD%\CMakeCache.txt" (echo ERROR: Build the game before running the release regression gate.& exit /b 20)
echo NATIVE REGRESSION: reusing the verified game build, SDL3 SDK and compiled core objects.
rem The main build configures BUILD_TESTING=ON. Build all remaining tests in parallel.
"%CMAKE_EXE%" --build "%BUILD%" --config Release --parallel
if errorlevel 1 exit /b 22
rem Run ALL registered CTest cases, using bounded parallelism. No tests omitted.
rem Individual test failures remain fatal; CTest prints failing output.
set "RFF_CTEST_WORKERS=4"
if defined RFF_CTEST_PARALLEL set "RFF_CTEST_WORKERS=%RFF_CTEST_PARALLEL%"
echo NATIVE REGRESSION: CTest running all tests with %RFF_CTEST_WORKERS% workers.
"%CMAKE_EXE%" -E env "CTEST_PARALLEL_LEVEL=%RFF_CTEST_WORKERS%" "%CMAKE_EXE%" --build "%BUILD%" --target test
exit /b %ERRORLEVEL%
