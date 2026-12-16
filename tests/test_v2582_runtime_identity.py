from pathlib import Path
root=Path(__file__).resolve().parents[1]
version=(root/'VERSION').read_text().strip()
s=(root/'engine/src/sector_demo.cpp').read_text()
assert f'RETRO FPS FACTORY {version}' in s
assert 'RETRO FPS FACTORY 2.57.5' not in s
assert f'v{version} - START HERE' in (root/'START_HERE.bat').read_text()
print('PASS runtime HUD, window title, launcher agree with release version')
