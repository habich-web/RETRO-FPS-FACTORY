from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
a=s.index("// v1.09: use the same bounded room-local luminaire falloff")
b=s.index("// v0.97: paired three-dimensional pilasters",a)
chunk=s[a:b]
assert chunk.count("litWallVertex(")==12
assert chunk.count("glBegin(GL_QUADS)")==1 and chunk.count("glEnd()")==1
assert "archStone(half,shoulder,apex,side,stone)" in s[s.index("// v1.08: raised stone"):a]
print("PASS: 12 illuminated voussoir corners and unchanged deterministic stone generation")
