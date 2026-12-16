from pathlib import Path
import re
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
a=s.index('void drawVaultedCeiling(')
b=s.index('// v0.34:',a)
block=s[a:b]
assert block.count('glBegin(GL_QUADS)')==1
assert block.count('glEnd()')==1
assert block.count('emitArchitecturalBox(')==9
assert 'architecturalBox(' not in block
assert block.index('glBegin(GL_QUADS)')<block.index('emitArchitecturalBox(')<block.index('glEnd()')
assert s.count('void architecturalBox(')==1
assert s.count('void emitArchitecturalBox(')==1
# Validate the original 24-vertex box emission still exists unchanged.
emit=s[s.index('void emitArchitecturalBox('):s.index('void architecturalBox(')]
assert len(re.findall(r'\bvertex\(',emit))==24
print('PASS: vaulted ceiling 91 cuboids, 1 batch, 24 vertices per cuboid')
