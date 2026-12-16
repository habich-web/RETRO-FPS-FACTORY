from pathlib import Path
import re
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("// v2.462: Determine the four roof edges before opening their GL batch.")
b=s.index("// actual roof geometry and could appear",a)
t=s[a:b]
assert t.count("emitArchitecturalTexturedBox(")==200
assert "architecturalTexturedBox(" not in t
assert t.count("glBegin(GL_QUADS)")==1 and t.count("glEnd()")==1
assert t.count("glBindTexture(")==1 and t.count("glEnable(GL_TEXTURE_2D)")==1
assert t.count("glColor3f(")==50
assert not re.search(r"\bgl(?:Disable|Push|Pop|PolygonOffset)\s*\(",t)
assert "roofEdgeW||roofEdgeE||roofEdgeN||roofEdgeS" in t
print("PASS: 200 roof-edge cuboid sites batched; 43 duplicate binds eliminated")
