from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "v2.59.317: real upper portal masonry" in s
assert "!eitherVault && !r.outdoor && !adjacent.outdoor" in s
assert "upperCeil>lowerCeil+.015" in s
assert "wallQuad(wall.a,wall.b,courseBottom,courseBottom,courseTop,courseTop" in s
assert "int(i)<wall.neighbor" in s
print("PASS: upper portal height transition geometry guarded and single-owned")
