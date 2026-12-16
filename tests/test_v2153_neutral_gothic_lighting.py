from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "bool neutralStone=false" in s
assert "if(neutralStone)green=std::min(green,red*1.04f+.015f);" in s
for vertex in ("p0,z00","p1,z10","p1,z11","p0,z01"):
 assert f"litWallVertex({vertex},r,g,bl,basalt)" in s
assert "const bool basalt=gothicMasonryRoom || mat==6;" in s
print("v2.153 Gothic wall lighting regression PASS")
