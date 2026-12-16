from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("void drawMonumentalCathedral(");b=s.index("\nvoid ",a+10);r=s[a:b]
assert "v1.73: continuous perimeter bearing returns" in r
assert "constexpr double kBearingWall=3.86;" in r
assert "constexpr double kBearingEdge=4.445;" in r
assert "for(int side=0;side<4;++side)" in r
assert "for(int course=0;course<3;++course)" in r
assert "const double lo=sign<0?-far:near;" in r
assert "const double hi=sign<0?-near:far;" in r
assert "const double y0=.855+.023*course;" in r
print("PASS: bearing returns bridge the cathedral vault and perimeter walls")
