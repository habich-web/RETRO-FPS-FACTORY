from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/renderer.cpp").read_text()
t=s.split("void drawWindowSector(",1)[1].split("// v2.57.9:",1)[0]
assert t.count("glBegin(GL_QUADS)")==3
assert t.count("glEnd()")==3
assert t.count("emitArchitecturalTexturedBox(")==12
assert "architecturalTexturedBox(" not in t
assert "gothicWindowSpandrel" in t
assert "if(w.rows[y][x]!='W')return;" in t
assert "glBindTexture(GL_TEXTURE_2D,architecturalTextures[0])" in t
print("PASS: 11 window drawing submissions consolidated into 3; spandrel and aperture geometry retained")
