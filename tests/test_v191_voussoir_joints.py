from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
block=s.split('auto slopedVaultCourse=',1)[1].split('auto curvedVaultRib=',1)[0]
assert 'v2.191: carved voussoir joints' in block
assert 'courseIndex>0 && courseIndex%3==0' in block
assert 'jointLength=.018' in block
assert 'glBegin(GL_QUADS);' in block and 'glEnd();' in block
assert block.count('glBegin(GL_QUADS);')==block.count('glEnd();')==6
assert 'const sector::V sideA=a+leftOffset*double(side);' in block
assert (Path(__file__).resolve().parents[1]/'VERSION').read_text().strip()in ('2.191.0','2.192.0')
print('PASS v191_voussoir_joints')
