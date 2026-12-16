from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "const double roofSpring=r.ceil-std::min(1.65,roomHeight*.20)" in s
assert "const int facets=7" in s
assert "1.10/(1.+.44*(dx*dx+dy*dy+dz*dz))" in s
assert "if(wall.neighbor>=0)continue;" in s
print("v0.87 architectural invariants PASS (source only)")
