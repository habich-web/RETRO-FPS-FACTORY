from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'engine/src/sector_demo.cpp').read_text()
assert s.count('RETRO FPS FACTORY '+(r/'VERSION').read_text().strip())>=2
assert 'RETRO FPS FACTORY 2.59.32' not in s
assert (r/'VERSION').read_text().strip().startswith('2.59.')
print('PASS current release shown in HUD and regenerated game window')
