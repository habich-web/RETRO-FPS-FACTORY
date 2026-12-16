from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/renderer.cpp").read_text()
for name in ("drawGrandRoofSpan","drawMonumentalArcade","drawGrandNaveRoof"):
 a=s.index("void "+name+"("); b=s.find("\nvoid ",a+5); part=s[a:b]
 assert part.count("glBegin(GL_QUADS);")==1, name
 assert part.count("glEnd();")==1, name
 assert part.index("glBegin(GL_QUADS);")<part.index("emitArchitecturalBox(")<part.index("glEnd();"),name
 assert "architecturalBox(" not in part,name
print("PASS roof batching structure")
