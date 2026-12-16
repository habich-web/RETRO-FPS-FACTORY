from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
for token in ("cathedralFloorSurface(bool alternate)","cathedralFloorTexture(false)","cathedralFloorTexture(true)","SINGLE-OWNER VAULT VISIBILITY RECONSTRUCTION", "roofPoint(u0,station-.024,.11)", "roofPoint(-.014,v0,.09)", "glTexCoord2d(p.x*.125,p.y*.125)"):
 assert token in s,token
assert "if(wall.neighbor>=0 || isDoorWall(index,wi,doors))continue;" in s
print("PASS v2.59.215 cathedral materials, floor atlas, vault panels, doorway guard")
