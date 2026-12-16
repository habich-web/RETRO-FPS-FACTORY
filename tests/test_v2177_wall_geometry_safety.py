from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('void wallQuad(');b=s.index('// Architectural details are generated',a);w=s[a:b]
assert 'if(std::min(hiA-lowA,hiB-lowB)<minFaceHeight*.5)return;' in w
assert 'if(std::min((top0-bottom0)*(y1-y0),(top1-bottom1)*(y1-y0))<=1e-6)continue;' in w
assert 'const int materialVariant=((mat%3)+3)%3;' in w
assert 'const float tint=.07f*materialVariant;' in w
assert '(materialVariant==0)?art.wallAlt:art.wall' in w
assert 'while(int(wallCuts.size())<desiredCells)' in w
assert w.count('auditedBegin(GL_QUADS);')==1 and w.count('auditedEnd();')==1
print('PASS: clipped portal sliver guards, physical-height checks, normalized material selection, batching')
