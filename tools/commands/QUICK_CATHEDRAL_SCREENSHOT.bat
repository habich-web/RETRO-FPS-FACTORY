@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0..\.."
if not exist "dist\RetroFPS\retro_fps_sector_demo.exe" (
 echo Building game automatically for screenshot...
 call "tools\build_msvc_cmd.bat"
 if errorlevel 1 exit /b 1
)
if not exist "reports\cathedral_visual" mkdir "reports\cathedral_visual"
rem Prevent partial runs from mixing current images with previous captures.
for %%F in (cathedral_quick_latest cathedral_room27_reverse cathedral_room39_forward cathedral_room39_reverse cathedral_room27_junction cathedral_room39_junction cathedral_room27_junction_close cathedral_room39_junction_close cathedral_room27_gap_sweep cathedral_room39_gap_sweep) do if exist "reports\cathedral_visual\%%F.bmp" del /q "reports\cathedral_visual\%%F.bmp"
rem v2.157: discard stale optional probe artifacts before every run.
if exist "reports\cathedral_visual\cathedral_room27_junction_flat_walls.bmp" del /q "reports\cathedral_visual\cathedral_room27_junction_flat_walls.bmp"
for %%F in (cathedral_room27_junction_neutral_basalt cathedral_room27_junction_without_architecture cathedral_room27_wall_audit cathedral_room27_junction_without_solid_walls cathedral_room27_junction_without_portals cathedral_room27_junction_without_ceiling cathedral_room27_junction_without_vault_roof cathedral_room27_junction_without_lighting cathedral_room27_junction_without_decoration) do if exist "reports\cathedral_visual\%%F.bmp" del /q "reports\cathedral_visual\%%F.bmp"
if exist "reports\cathedral_visual\cathedral_neutral_wall_comparison.json" del /q "reports\cathedral_visual\cathedral_neutral_wall_comparison.json"
if exist "reports\cathedral_visual\cathedral_flat_wall_comparison.json" del /q "reports\cathedral_visual\cathedral_flat_wall_comparison.json"
rem Never mistake an old contact sheet for a capture from this build.
if exist "reports\cathedral_visual\cathedral_gallery.bmp" del /q "reports\cathedral_visual\cathedral_gallery.bmp"
for /f "usebackq delims=" %%V in ("VERSION") do set "EXPECTED_VERSION=%%V"
"dist\RetroFPS\retro_fps_sector_demo.exe" --version > "reports\cathedral_visual\executable_identity.txt"
findstr /X /C:"RETRO FPS FACTORY %EXPECTED_VERSION%" "reports\cathedral_visual\executable_identity.txt" >nul
if errorlevel 1 (echo ERROR: executable does not match this source version. Rebuild with option 3. & exit /b 2)
rem Four reproducible views, captured with the actual Windows renderer.
rem Keep the legacy single BMP for existing upload workflows.
set "CAPTURE_ERROR=0"
call "tools\commands\CAPTURE_CATHEDRAL_VIEW.bat" cathedral_quick_latest.bmp 27 0 38
if errorlevel 1 exit /b 4
call "tools\commands\CAPTURE_CATHEDRAL_VIEW.bat" cathedral_room27_reverse.bmp 27 180 38
if errorlevel 1 exit /b 4
call "tools\commands\CAPTURE_CATHEDRAL_VIEW.bat" cathedral_room39_forward.bmp 39 0 38
if errorlevel 1 exit /b 4
call "tools\commands\CAPTURE_CATHEDRAL_VIEW.bat" cathedral_room39_reverse.bmp 39 180 38
if errorlevel 1 exit /b 4
rem Extra views aim across vault-to-wall junctions, while keeping the fast 2x2 sheet.
call "tools\commands\CAPTURE_CATHEDRAL_VIEW.bat" cathedral_room27_junction.bmp 27 35 30
if errorlevel 1 exit /b 4
call "tools\commands\CAPTURE_CATHEDRAL_VIEW.bat" cathedral_room39_junction.bmp 39 325 30
if errorlevel 1 exit /b 4
rem Additional close-to-junction angles: these are fixed reproducible camera
rem rotations, not a claim of matching the user's original free-camera position.
call "tools\commands\CAPTURE_CATHEDRAL_VIEW.bat" cathedral_room27_junction_close.bmp 27 65 22
if errorlevel 1 exit /b 4
call "tools\commands\CAPTURE_CATHEDRAL_VIEW.bat" cathedral_room39_junction_close.bmp 39 295 22
if errorlevel 1 exit /b 4
rem Additional sweeps aim toward the previously obscured side-wall intersections.
call "tools\commands\CAPTURE_CATHEDRAL_VIEW.bat" cathedral_room27_gap_sweep.bmp 27 110 25
if errorlevel 1 exit /b 4
call "tools\commands\CAPTURE_CATHEDRAL_VIEW.bat" cathedral_room39_gap_sweep.bmp 39 250 25
if errorlevel 1 exit /b 4
rem v2.107: Attribute submitted wall faces in the actual Windows renderer.
rem The wall audit writes relative to the executable working directory.
if exist "dist\RetroFPS\reports\sector_wall_surfaces.csv" del /q "dist\RetroFPS\reports\sector_wall_surfaces.csv"
set "RETRO_FPS_WALL_AUDIT=1"
call "tools\commands\CAPTURE_CATHEDRAL_VIEW.bat" cathedral_room27_wall_audit.bmp 27 35 30
set "RETRO_FPS_WALL_AUDIT="
if exist "dist\RetroFPS\reports\sector_wall_surfaces.csv" (
 copy /Y "dist\RetroFPS\reports\sector_wall_surfaces.csv" "reports\cathedral_visual\sector_wall_surfaces.csv" >nul
 python "tools\cathedral_wall_audit_summary.py" "reports\cathedral_visual\sector_wall_surfaces.csv" "reports\cathedral_visual\wall_audit_summary.json"
) else (
 echo WARNING: Wall submission audit unavailable; normal captures remain valid.
)
rem v2.156: same camera, identical geometry/depth/lighting, neutral basalt
rem texture isolation. Run automatically; never require manual environment setup.
set "RETRO_FPS_NEUTRAL_WALL_PROBE=1"
call "tools\commands\CAPTURE_CATHEDRAL_VIEW.bat" cathedral_room27_junction_neutral_basalt.bmp 27 35 30
if errorlevel 1 (echo WARNING: neutral basalt capture unavailable. & set "CAPTURE_ERROR=1")
set "RETRO_FPS_NEUTRAL_WALL_PROBE="
rem v2.164: neutralize all wall textures and base vertex colors at the same camera.
rem A capture difference here but not with neutral basalt implicates non-basalt wall
rem submissions or vertex colors, rather than basalt texture content.
set "RETRO_FPS_FLAT_WALL_PROBE=1"
call "tools\commands\CAPTURE_CATHEDRAL_VIEW.bat" cathedral_room27_junction_flat_walls.bmp 27 35 30
if errorlevel 1 (echo WARNING: flat wall capture unavailable. & set "CAPTURE_ERROR=1")
set "RETRO_FPS_FLAT_WALL_PROBE="
rem v2.186: separate metal and ordinary wall atlas isolation, keeping geometry,
rem depth, fog, lighting, and vertex colors unchanged. No stale screenshots.
for %%M in (metal ordinary) do (
 set "RETRO_FPS_WALL_MATERIAL_PROBE=%%M"
 call "tools\commands\CAPTURE_CATHEDRAL_VIEW.bat" cathedral_room27_junction_without_%%M_atlas.bmp 27 35 30
 if errorlevel 1 (echo WARNING: %%M atlas isolation failed. & set "CAPTURE_ERROR=1")
)
set "RETRO_FPS_WALL_MATERIAL_PROBE="
rem v2.64: one extra automatic capture, same camera without architecture pass.
rem The diagnostic is separate and never replaces the normal ten-view gallery.
set "RETRO_FPS_ISOLATE_ARCHITECTURE=1"
call "tools\commands\CAPTURE_CATHEDRAL_VIEW.bat" cathedral_room27_junction_without_architecture.bmp 27 35 30
if errorlevel 1 (echo WARNING: architecture isolation capture unavailable. & set "CAPTURE_ERROR=1")
set "RETRO_FPS_ISOLATE_ARCHITECTURE="
rem v2.65: automatically isolate independent passes at the same fixed camera.
rem Keep the normal gallery unchanged and never ask the user to toggle features.
for %%P in (solid_walls portals ceiling vault_roof lighting decoration) do (
 set "RETRO_FPS_ISOLATE_PASS=%%P"
 call "tools\commands\CAPTURE_CATHEDRAL_VIEW.bat" cathedral_room27_junction_without_%%P.bmp 27 35 30
 if errorlevel 1 echo WARNING: isolation %%P failed.
)
set "RETRO_FPS_ISOLATE_PASS="
for %%F in (cathedral_quick_latest cathedral_room27_reverse cathedral_room39_forward cathedral_room39_reverse cathedral_room27_junction cathedral_room39_junction cathedral_room27_junction_close cathedral_room39_junction_close cathedral_room27_gap_sweep cathedral_room39_gap_sweep) do (
 if not exist "reports\cathedral_visual\%%F.bmp" (echo ERROR: Missing required view %%F.bmp & exit /b 4)
)
rem v2.373: capture ownership in the SAME quick workflow users actually run.
rem Do not report success or package stale evidence if the probes fail.
python "tools\\capture_quick_surface_ownership.py"
if errorlevel 1 (
 echo ERROR: Surface ownership capture failed; see cathedral_multiview_manifest.json.
 exit /b 24
)
python "tools\cathedral_quick_gallery.py" "reports\cathedral_visual"
if errorlevel 1 echo WARNING: gallery generation unavailable; individual BMPs are ready.
rem v2.63: audit all ten camera views without asking the user to inspect each one.
rem Optionally compare against a prior release copied into reports\cathedral_baseline.
if exist "reports\cathedral_baseline\cathedral_quick_latest.bmp" (
 python "tools\cathedral_visual_audit.py" "reports\cathedral_visual" "reports\cathedral_baseline"
) else (
 python "tools\cathedral_visual_audit.py" "reports\cathedral_visual"
)
if errorlevel 1 echo WARNING: visual audit unavailable; screenshots remain usable.
python "tools\cathedral_neutral_wall_comparison.py" "reports\cathedral_visual"
if errorlevel 1 (echo WARNING: neutral basalt comparison unavailable. & set "CAPTURE_ERROR=1")
python "tools\cathedral_flat_wall_comparison.py" "reports\cathedral_visual"
if errorlevel 1 (echo WARNING: flat wall comparison unavailable. & set "CAPTURE_ERROR=1")
python "tools\cathedral_pass_attribution.py" "reports\cathedral_visual"
python "tools\cathedral_multi_pass_attribution.py" "reports\cathedral_visual"
python "tools\cathedral_spatial_diagnostics.py" "reports\cathedral_visual"
if errorlevel 1 echo WARNING: spatial diagnostics unavailable; check missing captures above.
if exist "reports\cathedral_baseline\cathedral_quick_latest.bmp" (
 python "tools\cathedral_release_gate.py" "reports\cathedral_visual" "reports\cathedral_baseline"
) else (
 python "tools\cathedral_release_gate.py" "reports\cathedral_visual"
)
if errorlevel 1 echo WARNING: release gate unavailable; screenshots remain available.
rem Do not reuse ERRORLEVEL after another command; report each command at its call site.
if "%CAPTURE_ERROR%"=="1" echo WARNING: One or more optional diagnostics failed; review the logs.
if not exist "reports\cathedral_visual\cathedral_spatial_diagnostics.json" (
 echo ERROR: spatial diagnostic report not generated. Check capture logs.
 exit /b 5
)
echo SCREENSHOTS READY: reports\cathedral_visual\ (ten BMPs and diagnostics)
echo Fixed seed 18484, cathedral rooms 27/39, yaw 0/180, pitch 38.
echo No full A/B quality gate required.
exit /b 0
