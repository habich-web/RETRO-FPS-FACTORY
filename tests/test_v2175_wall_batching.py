from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('void wallQuad(');b=s.index('// Architectural details are generated',a)
w=s[a:b]
assert w.count('auditedBegin(GL_QUADS);')==1
assert w.count('auditedEnd();')==1
assert w.index('auditedBegin(GL_QUADS);')<w.index('for(size_t ix=0;ix+1<wallCuts.size();++ix)')
assert w.index('auditedEnd();')>w.index('for(size_t iy=0;iy+1<heightCuts.size();++iy)')
assert 'glTexCoord2d(masonryU(p0,u*x0),z00*.28);v(p0,z00);' in w
assert 'glTexCoord2d(masonryU(p1,u*x1),z11*.28);v(p1,z11);' in w
print('PASS: one GL_QUADS submission per wall, with geometry and UVs retained')
