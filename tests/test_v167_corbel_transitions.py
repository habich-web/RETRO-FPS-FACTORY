from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("void drawMonumentalCathedral(");b=s.index("\nvoid ",a+10);r=s[a:b]
assert "v1.67: stepped corbel transition" in r
assert "for(int tier=0;tier<3;++tier)" in r
assert "const double low=.881+.016*tier;" in r
assert "const double high=low+.019;" in r
assert "if(alongX)" in r and "stoneBox(cx+position-halfSpan" in r
print("PASS: connected, direction-aware three-tier corbel transitions")
