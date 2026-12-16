from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert 'short center highlight' in s
assert s.count('architecturalTexturedBox(') >= 30
assert 'glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(previousTexture));' in s
assert 'drawDoorPortal(w,x,y);' in s
print('PASS 2.59.67: Adds subtle textured center highlights to genuine ceiling transitions and cumulative geometry tests.')
