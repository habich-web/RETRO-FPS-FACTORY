from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "if(family==2 && room.walls.size()>=4)" in s
assert "room.kind!=72 && room.kind!=73" not in s
assert "const bool cathedralBay=(room.kind==72 || room.kind==73);" in s
assert "validAnchorSide && ceilingSafe" in s
assert "archTop<=room.ceil-.18" in s
assert "++assemblyStats.accepted" in s
print("PASS v2.149 cathedral assemblies eligible with safety gates")
