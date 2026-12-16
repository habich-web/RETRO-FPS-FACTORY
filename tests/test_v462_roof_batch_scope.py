from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("// v2.462: Determine the four roof edges before opening their GL batch.")
b=s.index("// actual roof geometry and could appear",a)
t=s[a:b]
for d in "WENS":
    assert t.index("const bool roofEdge"+d+"=") < t.index("const bool roofEdgeBatch=")
assert t.count("glBegin(GL_QUADS)")==1 and t.count("glEnd()")==1
assert t.count("emitArchitecturalTexturedBox(")==200
assert t.count("glBindTexture(")==1
assert t.count("glColor3f(")==50
assert t.index("const bool roofEdgeBatch=")<t.index("glBegin(GL_QUADS)")
assert "const bool seamWest=roofEdgeW" in s
assert "roofSeamNeighbor" not in s
print("PASS v2.462: roof edge declarations precede use; batch and seam reuse verified")
