from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert '!roomHasVaultCanopy(r) && !roomUsesAdaptiveVault(r)' in s
assert 'the legacy perpendicular transverse rib grid' in s
assert 'for(int boss=2;boss<=2;++boss)' in s
assert 'if(wall.neighbor>=0 || isDoorWall(index,wi,doors))continue;' in s
assert 'for(int side=0;side<(bay==majorBays-1?2:1);++side)' in s
assert 'v1.18: staggered masonry courses' not in s
assert (Path(__file__).resolve().parents[1]/'VERSION').read_text().strip()=='2.59.227'
print('PASS: single roof framing owner, legacy crossbar gated, doorway guard, shared rib ownership')
