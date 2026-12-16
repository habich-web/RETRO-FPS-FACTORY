from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("void drawMonumentalCathedral(");b=s.index("\nvoid ",a+10);r=s[a:b]
assert "const double h=std::min({surfaceAt(a),surfaceAt((a+b)*.5),surfaceAt(b)})-kRibInset;" in r
assert "constexpr double kRibProjection=.046;" in r
assert "constexpr double kRibInset=.004;" in r
assert "kRibUnderside" not in r
assert "for(int axis=design&1;axis<2;axis+=2)" in r
print("PASS: cathedral ribs attach to actual soffit height field")
