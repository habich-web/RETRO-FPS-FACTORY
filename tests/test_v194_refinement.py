from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/sector_demo.cpp').read_text()
assert 'RETRO FPS FACTORY 1.94.0' in s
assert '// v1.94:' in s
assert 'roomFacingNormal(r,delta)' in s
assert 'SDLK_F8' in s and 'SDLK_F9' in s
print('PASS v1.194 source checks; runtime not verified')
