from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
block=s.split('auto slopedVaultCourse=',1)[1].split('auto curvedVaultRib=',1)[0]
assert block.count('glBegin(GL_QUADS);')==6, block.count('glBegin(GL_QUADS);')
assert block.count('glEnd();')==6, block.count('glEnd();')
assert block.index('glEnd();',block.index('for(int i=0;i<4;++i){const int j=(i+1)%4;')) < block.index('// v2.189: Close')
assert 'constexpr double soffitDrop=.024;' in block
assert 'for(int edgeIndex=1;edgeIndex<4;edgeIndex+=2)' in block
assert (Path(__file__).resolve().parents[1]/'VERSION').read_text().strip()in ('2.190.0','2.191.0','2.192.0')
print('PASS v190_gl_batch_integrity')
