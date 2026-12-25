@echo off
setlocal
cd /d "%~dp0\..\.." || exit /b 1
echo 1. All LOD techniques
echo 2. Detail LOD only
echo 3. Vault LOD only
echo 4. Far culling only
echo 5. All LOD plus wall cache
echo 6. Wall cache plus GPU buffers
echo 7. All LOD plus wall cache and GPU buffers
choice /c 1234567 /n /m "Choose benchmark: "
if errorlevel 7 (set "variant=combined_vbo") else if errorlevel 6 (set "variant=vbo") else if errorlevel 5 (set "variant=combined") else if errorlevel 4 (set "variant=far") else if errorlevel 3 (set "variant=vault") else if errorlevel 2 (set "variant=detail") else if errorlevel 1 (set "variant=all") else (exit /b 1)
python "tools\fixed_lod_sweep.py" --variant "%variant%"
if errorlevel 1 (
  echo Comparison failed. No new measurement accepted.
  pause
  exit /b 1
)
echo See reports\fixed_lod*.json
pause
