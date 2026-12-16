from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("void drawMonumentalCathedral(");b=s.index("\nvoid ",a+10);r=s[a:b]
assert "v1.62: six-face stone shading" in r
assert "const auto stoneBox=" in r
assert "stoneR=r;stoneG=g;stoneB=b;" in r
assert "face(1.08f)" in r and "face(.49f)" in r
assert r.count("stoneBox(")>30
assert "glColor3f(stoneR,stoneG,stoneB);" in r
print("PASS: directional cathedral masonry face shading source contract")
