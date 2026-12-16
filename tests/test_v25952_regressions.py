from pathlib import Path
root=Path(__file__).resolve().parents[1]
assert "if errorlevel 10 exit /b 0" in (root/'START_HERE.bat').read_text()
assert "'RETRO FPS FACTORY '+" in (root/'tests/test_v25930_wall_state.py').read_text()
assert "requires compiled executable identity" in (root/'tests/test_v25925_report_package.py').read_text()
print('PASS v2.59.52 updated legacy assertions for version, menu and provenance')
