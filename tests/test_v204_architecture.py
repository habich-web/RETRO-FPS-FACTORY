from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/sector_demo.cpp').read_text()
assert 'v2.04:' in s
assert 'RETRO FPS FACTORY 2.04.0' in s
assert 'roomFacingNormal(r,edge)' in s
assert 'SDLK_F8' in s and 'SDLK_F9' in s
print('PASS v204 architecture source checks')
