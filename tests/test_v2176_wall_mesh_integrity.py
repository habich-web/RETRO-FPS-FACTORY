from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('void wallQuad(');b=s.index('// Architectural details are generated',a);w=s[a:b]
assert 'const int desiredCells=std::min(32,std::max(columns,int(wallCuts.size())));' in w
assert 'while(int(wallCuts.size())<desiredCells)' in w
assert 'if(gap>largest)' in w and 'wallCuts.push_back(midpoint);' in w
assert 'if(x1-x0<=1e-6)continue;' in w
assert 'if(y1-y0<=1e-6)continue;' in w
assert w.count('auditedBegin(GL_QUADS);')==1 and w.count('auditedEnd();')==1
assert 'const bool basalt=gothicMasonryRoom || mat==6;' in w
print('PASS: bounded longest-span tessellation, bay retention, zero-area guards, single wall batch')
