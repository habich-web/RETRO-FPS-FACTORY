from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
block=s.split("// v2.194: give the two projecting underside arrises real side faces.")[1].split("// v2.191:")[0]
assert "for(double fraction : {.72, .72-arrisWidth})" in block
assert "glBegin(GL_QUADS);" in block and "glEnd();" in block
assert "h1-thickness-soffitDrop-arrisDrop" in block
print("PASS v2194 bounded solid underside arrises")
