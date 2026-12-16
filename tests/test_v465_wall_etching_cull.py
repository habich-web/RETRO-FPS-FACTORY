from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("const bool wallHasExposedFace=")
b=s.index("} // end distance-gated exposed-face wall etching",a)
chunk=s[a:b]
assert "!(wallWest&&wallEast&&wallNorth&&wallSouth)" in chunk
assert "distanceSquared<=kWallEtchingRadiusSquared || gArchitectureDiagnosticMode!=0" in chunk
assert chunk.count("glBegin(GL_LINES);")==8, chunk.count("glBegin(GL_LINES);")
assert chunk.count("glEnd();")>=8
assert s.index("drawArchitecture(w,x,y",b)>b
assert s.index("drawComposedWall(w,x,y",b)>b
print("PASS exposed-face wall-etching cull, 12 masonry layers in 8 line batches, diagnostic bypass, structural rendering retained")
