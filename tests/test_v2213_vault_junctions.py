from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
assert "constexpr int kSubsteps=6;" in s
assert "std::min(.003,segmentLength*.05)" in s
assert "const double half=.025;" in s
assert "const double ribDepth=.025+.009*crown;" in s
assert "const double clearance=.006;" in s
assert "if(ix==0 && iz==0)continue" in s
assert "stoneDiagonalRib(cx+startX" in s
print("PASS vault junction geometry")
