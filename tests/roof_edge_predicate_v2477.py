from pathlib import Path
import re
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
a=s.index('   if(roofEdgeBatch){');b=s.index('   } // roofEdgeBatch',a)
chunk=s[a:b]
assert 'roofOwner>0 && !outdoor(w,x,y)' not in chunk
assert 'ownerAt(' not in chunk
assert 'const bool west=roofEdgeW, east=roofEdgeE;' in chunk
assert 'const bool north=roofEdgeN, south=roofEdgeS;' in chunk
assert chunk.count('emitArchitecturalTexturedBox(')>=190
assert 'glBegin(GL_QUADS)' in chunk and 'glEnd();' in chunk
print('PASS roof-edge predicate hoisting, seam reuse, and geometry preservation')
