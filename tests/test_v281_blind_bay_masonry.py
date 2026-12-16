from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/sector_demo.cpp').read_text()
assert 'v2.281: a blind bay is masonry' in s
assert 'v2.281: gallery shadow is a blind' in s
assert 'const double bayHeight=high-low;' in s
assert 'if(wall.neighbor>=0 || isDoorWall(index,wi,doors))continue;' in s
print('PASS v281_backed_blind_bay_masonry')
