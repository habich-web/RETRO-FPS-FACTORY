from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const int segments=32;' in s
assert s.count('RETRO FPS FACTORY 2.51.0')>=3
print('v2.47.0 targeted checks PASS')
