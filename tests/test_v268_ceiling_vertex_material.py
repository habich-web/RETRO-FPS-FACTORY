from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
start=s.index('void surface(');end=s.index('void wallQuad(',start)
roof=s[start:end]
assert 'r.kind>=72 && r.kind<=79' in roof
assert 'gothicCeiling?art.basalt' in roof
assert 'gothicCeiling?brightness*.91f:brightness' in roof
assert 'gothicCeiling?brightness*.88f:brightness' in roof
assert 'gothicCeiling?brightness*.84f:brightness' in roof
assert roof.index('glEnable(GL_TEXTURE_2D)') < roof.index('glBindTexture(GL_TEXTURE_2D,gothicCeiling')
assert 'litWallVertex(p,ceiling?r.ceil:r.floorAt(p),\n  gothicCeiling?' in roof
print('PASS v2.68 ceiling vertex color, material and texture state')
