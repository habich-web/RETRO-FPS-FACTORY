from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s[s.index("void drawExteriorFacade("):s.index("// v0.9.76:",s.index("void drawExteriorFacade("))]
b=s[s.index("void drawComposedWall("):s.index("void drawCathedralPowerBays(")]
assert a.count("glBegin(GL_QUADS)")==2 and a.count("glEnd();")==2
assert b.count("glBegin(GL_QUADS)")==3 and b.count("glEnd();")==3
assert "wallMountedBox(" not in a and "wallMountedBox(" not in b
assert a.count("emitWallMountedBox(")==4
assert b.count("emitWallMountedBox(")>=9
assert a.index("glEnd();")<a.index("glBindTexture(GL_TEXTURE_2D,architecturalTextures[0])")
assert b.index("glEnd();")<b.index("glBindTexture(GL_TEXTURE_2D,architecturalTextures[0])")
print("PASS facade batches: GL begin/end balance, texture boundaries, geometry emission")
