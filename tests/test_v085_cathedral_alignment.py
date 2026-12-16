from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "const double ex=(maxX-minX)*.485;" in s
assert "const double spring=r.ceil-std::min(1.65,height*.20);" in s
assert "const double rise=std::min(1.18,height*.14);" in s
assert "const double ex=sx*.485,ey=sy*.485;" in s
assert "const double spring=r.ceil-std::min(1.65,h*.20);" in s
assert "const double rise=std::min(1.18,h*.14);" in s
assert "ribZ(t0,-.10)" in s and "beamZ(t0,-halfWidth)" in s
print("PASS: v0.85 cathedral lighting alignment and rib-surface source invariants")
