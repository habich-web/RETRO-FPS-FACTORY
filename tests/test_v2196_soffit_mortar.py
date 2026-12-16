from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/sector_demo.cpp').read_text()
block=s.split('// v2.196: subtle transverse mortar seams')[1].split('// v2.191:')[0]
assert 'courseIndex>0 && courseIndex%3==0' in block
assert 'seamFraction=.022' in block
assert 'std::min(seamFraction,.012/length)' in block
assert 'a+(b-a)*boundedFraction' in block
assert 'glBegin(GL_QUADS)' in block
assert 'soffitDrop-.001' in block
assert 'stoneBox(' not in block
print('PASS v2.196 bounded soffit mortar seams')
