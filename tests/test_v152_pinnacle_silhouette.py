from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
a=s.index('// v1.52: chamber-scale corner pinnacles')
b=s.index('// v1.47: coordinated Gothic clerestory',a)
r=s[a:b]
assert 'for(int sx=-1;sx<=1;sx+=2)for(int sy=-1;sy<=1;sy+=2)' in r
assert 'const int pinnacleProfile=int((seed>>19)&3u)' in r
assert 'const int crownTiers=5+pinnacleProfile' in r
assert 'const double towerBase=.925' in r
assert 'architecturalBox(px-shaftHalf' in r
assert 'for(int tier=0;tier<crownTiers;++tier)' in r
print('PASS: four grounded seeded corner pinnacles with tiered crowns')
