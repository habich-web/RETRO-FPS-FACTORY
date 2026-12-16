from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("void drawMonumentalCathedral(");b=s.index("\nvoid ",a+10);r=s[a:b]
assert "const auto setBoxTint=" in r
assert "stoneR=std::clamp(red,0.f,1.f)" in r
assert "stoneG=std::clamp(green,0.f,1.f)" in r
assert "stoneB=std::clamp(blue,0.f,1.f)" in r
assert "if(amber)setBoxTint(" in r and "else setBoxTint(.085f*glow" in r
assert "setBoxTint(.82f*brightness" in r and "setBoxTint(.13f*brightness" in r
assert "glColor3f(sample.r,sample.g,sample.b)" in r
assert "glColor3f(.35f*mortar,.39f*mortar,.44f*mortar)" in r
assert "face(1.08f)" in r and "face(.49f)" in r
print("PASS: cathedral glass, lantern, and trim tints reach face-shaded boxes")
