from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
s=(root/'engine/src/renderer.cpp').read_text()
a=s.index('const bool stepsTile=elevationTile')
b=s.index('if(outdoor(w,x,y)){',a)
block=s[a:b]
assert block.count('glBegin(GL_QUADS)')==1, 'Floor tile should use one GL batch'
assert block.count('glEnd()')==1
assert 'if(stepsTile && i<segments-1)' in block
assert 'std::abs(next-zb)>.0001' in block
assert block.index('glBegin(GL_QUADS)') < block.index('for(int i=0;i<segments;++i)') < block.index('glEnd()')
assert block.count('texturedVertex(')==4
assert 'glColor3f(.43f*sectorLight' in block
assert (root/'VERSION').read_text().strip()=='2.460.0'
print('PASS v2.460 floor treads/risers batching, material and color preservation, version')
