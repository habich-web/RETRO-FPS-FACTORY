@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0..\.."
if not exist "reports" mkdir "reports"
for %%F in (reports\cathedral_view_seed18484_room*_yaw*.bmp) do if exist "%%F" del /q "%%F"
for %%F in (geometry_visibility_report.json geometry_visibility_control.bmp geometry_visibility_walls.bmp geometry_visibility_ceilings.bmp) do if exist "reports\%%F" del /q "reports\%%F"
if exist "reports\cathedral_room_audit.json" del /q "reports\cathedral_room_audit.json"
if exist "reports\architecture_occlusion_audit.json" del /q "reports\architecture_occlusion_audit.json"
for %%F in (reports\architecture_visibility_room*_*.bmp) do if exist "%%F" del /q "%%F"
if exist "reports\cathedral_multiview_manifest.json" del /q "reports\cathedral_multiview_manifest.json"
for %%F in (renderer_visibility_report.json renderer_visibility_control.bmp renderer_visibility_probe.bmp) do if exist "reports\%%F" del /q "reports\%%F"
if exist "reports\cathedral_multiview_pale_audit.json" del /q "reports\cathedral_multiview_pale_audit.json"
for %%F in (cathedral_primitive_candidates_seed18484.json cathedral_primitives_seed18484.csv cathedral_wall_candidates_seed18484.json cathedral_wall_surfaces_seed18484.csv cathedral_door_apertures_seed18484.csv cathedral_first_frame_seed18484.bmp cathedral_geometry_seed18484.csv) do if exist "reports\%%F" del /q "reports\%%F"
if not exist "dist\RetroFPS\retro_fps_sector_demo.exe" (
 echo ERROR: Build first using START_HERE.bat option 3.
 set "RC=1"
 goto PACKAGE
)
"dist\RetroFPS\retro_fps_sector_demo.exe" --version > "reports\cathedral_executable_identity.txt"
if errorlevel 1 (echo ERROR: identity probe execution failed & set "RC=13" & goto PACKAGE)
for /f "usebackq delims=" %%V in ("VERSION") do set "EXPECTED_VERSION=%%V"
findstr /X /C:"RETRO FPS FACTORY %EXPECTED_VERSION%" "reports\cathedral_executable_identity.txt" >nul
if errorlevel 1 (echo ERROR: Stale executable detected. Rebuild before capture. & set "RC=13" & goto PACKAGE)
if errorlevel 1 (echo ERROR: executable identity probe failed & set "RC=13" & goto PACKAGE)
py -3 "tools\cathedral_capture_preflight.py" --exe "dist\RetroFPS\retro_fps_sector_demo.exe" --reports "reports"
if errorlevel 1 (echo ERROR: Cathedral preflight failed; see reports\cathedral_capture_preflight.json & set "RC=21" & goto PACKAGE)
echo RETRO FPS FACTORY %EXPECTED_VERSION% - REPRODUCIBLE SECTOR TEST SEED 18484
echo F8: reveal architectural geometry through walls
echo F9: hide opaque solid wall backing
echo NOTE: this fixed seed is reproducible; cathedral presence is checked below.
pushd "dist\RetroFPS"
"retro_fps_sector_demo.exe" --seed 18484 --validate --geometry-report "..\..\reports\cathedral_geometry_seed18484.csv"
if errorlevel 1 (popd & set "RC=2" & goto PACKAGE)
rem v2.59.176: a deterministic first-frame capture and wall geometry trace
rem are produced by one short non-interactive engine run.
if not exist "reports" mkdir "reports"
if exist "reports\sector_wall_surfaces.csv" del /q "reports\sector_wall_surfaces.csv"
if exist "reports\cathedral_door_apertures.csv" del /q "reports\cathedral_door_apertures.csv"
if exist "reports\cathedral_first_frame_seed18484.bmp" del /q "reports\cathedral_first_frame_seed18484.bmp"

set "RETRO_FPS_WALL_AUDIT=1"
set "RETRO_FPS_PRIMITIVE_AUDIT=1"
echo Capturing deterministic frame and actual wall geometry for seed 18484...
"retro_fps_sector_demo.exe" --seed 18484 --capture "..\..\reports\cathedral_first_frame_seed18484.bmp"
set "RC=%ERRORLEVEL%"
set "RETRO_FPS_WALL_AUDIT="
set "RETRO_FPS_PRIMITIVE_AUDIT="
popd
if not "%RC%"=="0" (
 echo ERROR: Cathedral automatic capture failed, exit=%RC%.
 goto PACKAGE
)
if not exist "reports\cathedral_first_frame_seed18484.bmp" (
 echo ERROR: Capture returned success but no image was written.
 set "RC=4"
 goto PACKAGE
)
if not exist "dist\RetroFPS\reports\sector_wall_surfaces.csv" (
 echo ERROR: Capture returned success but no wall audit was written.
 set "RC=5"
 goto PACKAGE
)
if not exist "dist\RetroFPS\reports\sector_architecture_primitives.csv" (
 echo ERROR: Capture returned success but no primitive audit was written.
 set "RC=8"
 goto PACKAGE
)
copy /Y "dist\RetroFPS\reports\sector_architecture_primitives.csv" "reports\cathedral_primitives_seed18484.csv" >nul
copy /Y "dist\RetroFPS\reports\sector_wall_surfaces.csv" "reports\cathedral_wall_surfaces_seed18484.csv" >nul
if not exist "dist\RetroFPS\reports\cathedral_door_apertures.csv" (
 echo ERROR: Capture returned success but no door aperture audit was written.
 set "RC=7"
 goto PACKAGE
)
copy /Y "dist\RetroFPS\reports\cathedral_door_apertures.csv" "reports\cathedral_door_apertures_seed18484.csv" >nul
py -3 "tools\analyze_wall_surfaces.py" "reports\cathedral_wall_surfaces_seed18484.csv" --apertures "reports\cathedral_door_apertures_seed18484.csv" --output "reports\cathedral_wall_candidates_seed18484.json"
if errorlevel 1 (set "RC=6" & goto PACKAGE)
py -3 "tools\analyze_architecture_primitives.py" "reports\cathedral_primitives_seed18484.csv" --output "reports\cathedral_primitive_candidates_seed18484.json"
if errorlevel 1 (set "RC=9" & goto PACKAGE)
py -3 "tools\check_doorway_primitives.py" "reports\cathedral_primitives_seed18484.csv" "reports\cathedral_door_apertures_seed18484.csv" --output "reports\cathedral_doorway_primitive_overlap_seed18484.json"
if errorlevel 1 (set "RC=10" & goto PACKAGE)
echo Capturing additional fixed cathedral camera views...
py -3 "tools\capture_cathedral_views.py" --exe "dist\RetroFPS\retro_fps_sector_demo.exe" --geometry "reports\cathedral_geometry_seed18484.csv" --reports "reports" --seed 18484
if errorlevel 1 (echo ERROR: Multiview capture incomplete; see cathedral_multiview_manifest.json & set "RC=11")
echo Checking whether dark cathedral openings expose uncovered framebuffer pixels...
py -3 "tools\audit_cathedral_void_probe.py" --reports "reports"
if errorlevel 1 (echo WARNING: Void-probe evidence incomplete. & set "RC=21")
echo Classifying depth-tested ceiling, wall, and vault surfaces...
py -3 "tools\audit_cathedral_surface_owner.py" --reports "reports"
py -3 "tools\audit_cathedral_green_ownership.py" --reports "reports"
if errorlevel 1 (echo WARNING: Surface-owner diagnostic unavailable. & set "RC=22")
echo Correlating depth occupancy with the unclassified cathedral regions...
py -3 "tools\audit_cathedral_depth_ownership.py" --reports "reports"
if errorlevel 1 (echo WARNING: Depth-owner correlation incomplete. & set "RC=23")
echo Auditing existing architectural submissions in captured rooms...
py -3 "tools\audit_cathedral_rooms.py" --primitives "reports\cathedral_primitives_seed18484.csv" --manifest "reports\cathedral_multiview_manifest.json" --output "reports\cathedral_room_audit.json"
if errorlevel 1 (echo WARNING: Room-by-room architecture audit unavailable. & set "RC=17")
echo Comparing identical-camera architecture with F8 and F9 diagnostics...
py -3 "tools\audit_architecture_occlusion.py" --exe "dist\RetroFPS\retro_fps_sector_demo.exe" --reports "reports" --manifest "reports\cathedral_multiview_manifest.json"
if errorlevel 1 (echo WARNING: Architecture occlusion capture unavailable. & set "RC=19")
py -3 "tools\white_slab_capture_audit.py" "reports\cathedral_multiview_pale_audit.json" reports\cathedral_view_seed18484_room*_yaw*.bmp
if errorlevel 1 (echo ERROR: Multiview pale-area audit unavailable. & set "RC=12")
echo Proving active renderer and capture path with A/B screenshot pair...
py -3 "tools\verify_renderer_visibility.py" --exe "dist\RetroFPS\retro_fps_sector_demo.exe" --reports "reports" --room 27
if errorlevel 1 (echo ERROR: Renderer visibility probe did not produce expected image change. & set "RC=15")
echo Testing real wall and ceiling geometry path (not a postprocess patch)...
py -3 "tools\verify_geometry_visibility.py" --exe "dist\RetroFPS\retro_fps_sector_demo.exe" --reports "reports" --room 27
if errorlevel 1 (echo WARNING: Real geometry visibility requires inspection of report/images. & set "RC=16")
echo Creating a gallery and objective visual metrics from the eight real screenshots...
py -3 "tools\cathedral_visual_evidence.py" --reports "reports"
if errorlevel 1 (echo WARNING: Visual gallery incomplete. & set "RC=14")
echo Measuring upper-screen dark and pale regions in roof-facing captures...
py -3 "tools\cathedral_screen_space_audit.py" --reports "reports"
if errorlevel 1 (echo WARNING: Screen-space audit incomplete. & set "RC=20")
echo EVIDENCE READY: reports\cathedral_primitives_seed18484.csv
echo EVIDENCE READY: reports\cathedral_primitive_candidates_seed18484.json
echo EVIDENCE READY: reports\cathedral_first_frame_seed18484.bmp
echo EVIDENCE READY: reports\cathedral_door_apertures_seed18484.csv
 echo EVIDENCE READY: reports\cathedral_wall_candidates_seed18484.json
:PACKAGE
echo.
echo Creating your ONE-FILE upload package...
py -3 "tools\package_cathedral_reports.py" --reports "reports" --output "reports\UPLOAD_TO_CHATGPT.zip"
set "PACKAGE_RC=%ERRORLEVEL%"
echo.
echo ============================================================
echo   UPLOAD THIS FILE TO CHATGPT:
echo   %CD%\reports\UPLOAD_TO_CHATGPT.zip
echo ============================================================
if not "%PACKAGE_RC%"=="0" (
 echo WARNING: Some required reports were missing or invalid; the ZIP includes a manifest explaining why.
 if not defined RC set "RC=%PACKAGE_RC%"
)
if defined RC exit /b %RC%
exit /b 0
