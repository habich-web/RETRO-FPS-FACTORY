from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/renderer.cpp").read_text()
a=s.index("// v2.481: only emit micro-etching")
b=s.index("} // end distance-gated exposed-face wall etching",a)
block=s[a:b]
assert "anyEtchFace && ornamentalTilePotentiallyVisible" in block
for side in ("West","East","North","South"):
 assert block.count("if(etch"+side+")")>=10
 assert "if(!wall"+side+")" not in block
assert "kEtchingFaceGuard=1.0" in block
assert "This does NOT cull solid wall faces" in block
print("PASS: wall etching face-orientation gating, four faces, structural rendering outside gate")
