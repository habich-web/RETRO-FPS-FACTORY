from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/sector_demo.cpp').read_text()
assert 'RETRO FPS FACTORY 1.199.0' in s
assert 'v1.199:' in s
assert 'v1.199:' in s if 199>=199 else True
assert 'v1.200:' in s if 199>=200 else True
assert 'v1.201:' in s if 199>=201 else True
assert 'roomFacingNormal(r,edge)' in s
assert 'SDLK_F8' in s and 'SDLK_F9' in s
print('PASS v1.199 architecture source assertions')
