from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "v2.119: a load-bearing blind-arcade frame" in s
assert "const double frameHalf=half*.69" in s
assert "const double frameBase=panelLow+.17" in s
assert "const double crownZ=high-.025" in s
assert "if(cathedralBayType==1 && panelHigh-panelLow>3.15 && half>.70" in s
print("v2.119 blind arcade frame checks PASS")
