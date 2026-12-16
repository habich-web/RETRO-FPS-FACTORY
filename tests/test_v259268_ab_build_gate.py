from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'tools/commands/AUTO_ARCHITECTURE_AB.bat').read_text()
assert 'call :BUILD_FOR_CAPTURE' in s
assert 'set "AB_BUILD_RC=%ERRORLEVEL%"' in s
assert 'if "%AB_BUILD_RC%"=="2"' in s
assert 'if "%AB_BUILD_RC%"=="0" exit /b 0' in s
assert 'if errorlevel 1 exit /b 1' in s
assert r'if not exist "dist\RetroFPS\retro_fps_sector_demo.exe"' in s
assert r'call "tools\commands\TEST_CATHEDRAL.bat"' in s
assert 'set "RETRO_FPS_HIDE_ASSEMBLIES=1"' in s
assert 'architecture_ab_normal.zip' in s and 'architecture_ab_hidden.zip' in s
print('PASS: blocked visual gate permits captures; real build failures remain fatal')
