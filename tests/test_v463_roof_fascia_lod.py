from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("// v2.463: Preserve all near-field Gothic fascia")
b=s.index("// actual roof geometry and could appear",a)
t=s[a:b]
assert "distanceSquared<=kRoofFasciaDetailRadiusSquared" in t
assert "20.0*20.0" in t
assert t.count("emitArchitecturalTexturedBox(")==200
assert t.count("glBegin(GL_QUADS)")==1 and t.count("glEnd()")==1
assert t.index("if(roofEdgeBatch){")<t.index("glBegin(GL_QUADS)")<t.index("emitArchitecturalTexturedBox(")<t.index("glEnd()")<t.index("} // roofEdgeBatch")
assert "const bool seamWest=roofEdgeW" in t
assert s.index("drawOwnedRoofBackingTile(w,x,y")<a
assert "const bool localCeilingCandidate=roofOwner==0" in s
print("PASS v2.463: 200 detail emitters distance-gated, structural roof preserved")
