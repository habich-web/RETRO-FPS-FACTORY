from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'engine/src/renderer.cpp').read_text()
assert 'glEnable(GL_TEXTURE_2D)' in s
assert 'v2.59.40' in s
assert 'drawDoorPortal(w,x,y)' in s
assert 'if(roofOwner==9)' in s
assert tuple(map(int,(r/'VERSION').read_text().strip().split('.'))) >= (2,59,40)
print('PASS: v2.59.40 visual geometry source contract')
