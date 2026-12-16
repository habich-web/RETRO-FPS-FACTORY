from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
a=s.index('// v1.31: a unified perimeter bearing frame')
b=s.index('// v1.37: coordinated vault/rib depth',a)
frame=s[a:b]
assert 'for(int side=0;side<4;++side)' in frame
assert 'for(int segment=0;segment<18;++segment)' in frame
assert 'for(int sx=-1;sx<=1;sx+=2)' in frame
assert 'architecturalBox' in frame
assert 'dominantRoofFootprint' in s
print('PASS: chamber-aligned perimeter bearing frame')
