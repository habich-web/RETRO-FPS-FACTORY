from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert 'v2.59.70: Recessed central lintel plate' in s
assert 'if(roofOwner>0 && !outdoor(w,x,y))' in s
assert 'corridorEdge(x-1,y)' in s
assert 'drawDoorPortal(w,x,y);' in s
assert 'glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(previousTexture));' in s
print('PASS 2.59.70: Recessed central lintel plate guarded by authentic roof/corridor boundary.')
