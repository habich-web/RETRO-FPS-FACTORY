from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("void renderScene(");r=s[a:]
wall=r.index("if(w.solid(x,y)){")
base=r.index("glEnable(GL_POLYGON_OFFSET_FILL);",wall)
bias=r.index("glPolygonOffset(1.f,1.f);",base)
surface=r.index("glBegin(GL_QUADS);",bias)
restore=r.index("glDisable(GL_POLYGON_OFFSET_FILL);",surface)
decor=r.index("drawComposedWall(w,x,y",restore)
assert wall<base<bias<surface<restore<decor
assert r.index("drawCathedralPowerBays(w,x,y",decor)>decor
print("PASS: base vertical walls are depth-biased and restored before relief")
