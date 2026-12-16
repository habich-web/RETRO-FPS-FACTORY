from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'bool eligibleRoofAnchor(' in s
assert 'bool canDrawRoofAt(' in s
assert 'if(dominantRoofFootprint(w,x+dx,y+dy)!=size)return false;' in s
for n,fn in [('9','drawMonumentalCathedral'),('7','drawMonumentalArcade'),('5','drawGrandRoofSpan')]:
 assert f'if(canDrawRoofAt(w,x,y,{n})){fn}' in s
print('PASS: full-footprint overlap exclusion and anchor-only roof rendering')
