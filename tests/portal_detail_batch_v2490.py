from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/renderer.cpp").read_text()
a=s.index("// v2.490: three consecutive portal masonry passes")
b=s.index("glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(previousTexture));",a)
section=s[a:b]
assert section.count("glBegin(GL_QUADS)")==1
assert section.count("glEnd();")==1
assert section.count("emitArchitecturalTexturedBox(")==6
assert "architecturalTexturedBox(" not in section.replace("emitArchitecturalTexturedBox(","")
for name in ["engaged portal jamb courses","shallow recessed lintel engraving","paired lintel-end chisel accents"]: assert name in section
assert "glColor3f(.58f*warmStone" in section and "glColor3f(.31f,.36f,.42f)" in section
print("PASS portal detail batching: three masonry passes, one draw call, six preserved emission sites")
