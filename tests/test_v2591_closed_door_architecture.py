from pathlib import Path
import re
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "static bool isDoorWall(" in s
assert "d.otherRoom==static_cast<int>(room)&&d.otherWall==static_cast<int>(wall)" in s
assert s.count("const bool doorway=isDoorWall(index,j,doors);")==2
assert "if(wall.neighbor>=0 || isDoorWall(index,wi,doors))continue;" in s
assert s.count("if(wall.neighbor>=0 || isDoorWall(index,wi,doors))continue;")>=2
print("PASS: all four decorative passes respect closed door ownership")
