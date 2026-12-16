from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('// v2.59.317: real upper portal masonry')
b=s.index('auto a=wall.a,b=wall.b;',a)
part=s[a:b]
assert 'const double courseTop=upperCeil;' in part
assert 'upperCeil+roofJointOverlap' not in part
assert 'courseTop>courseBottom+.01' in part
print('PASS upper portal course terminates at higher room ceiling')
