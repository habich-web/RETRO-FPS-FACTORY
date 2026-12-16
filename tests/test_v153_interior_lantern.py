from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
a=s.index('// v1.53: chamber-scale suspended crossing lantern')
b=s.index('// v1.21: four paired Gothic arcade crowns',a)
r=s[a:b]
assert 'lanternStyle=int((seed>>23)&3u)' in r
assert 'for(int axis=0;axis<2;++axis)' in r
assert 'for(int side=0;side<4;++side)' in r
assert 'for(int sx=-1;sx<=1;sx+=2)for(int sy=-1;sy<=1;sy+=2)' in r
assert 'architecturalBox(cx-.23,.670' in r
assert 'lowest y=.645' in r
print('PASS: centered, suspended, visible nave lantern source contract')
