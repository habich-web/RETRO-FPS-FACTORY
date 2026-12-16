from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
a=s.index('// v2.59.47: recessed shadow joint');b=s.index('// v2.59.0: The old narrow',a);t=s[a:b]
assert t.count('architecturalTexturedBox(')==4
assert 'roofOwner>0' in t and '==0' in t
assert 'glEnable(GL_TEXTURE_2D)' in t
assert 'stoneBox(' not in t
print('PASS bounded textured ceiling shadow joints, no out-of-scope helper')
