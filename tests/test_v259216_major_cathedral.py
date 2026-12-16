from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
for token in ("v2.59.216: monumental wall-bay composition", "cathedralBayType==1 && panelHigh>panelLow+3.0", "const int cathedralBayType=(int(wi)*3+bi*5+int(theme&7u))%4", "const float ambient=.48f+.17f*altitude", "const int base=alternate?96:112", "const bool grout=tx<4||ty<4", "if(wall.neighbor>=0 || isDoorWall(index,wi,doors))continue;"):
 assert token in s,token
print("PASS v2.59.216 wall bay variation, heraldry, lighting, floor material and portal guard")
