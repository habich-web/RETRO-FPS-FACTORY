from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "v2.118: paired carved tracery transoms" in s
assert "v2.118: a shallow hood mould" in s
assert "if(cathedralBayType==1 && panelHigh-panelLow>3.15 && half>.70" in s
assert "const double innerHalf=laneHalf*.49" in s
assert "std::min(high-.045,tip+.055)" in s
print("v2.118 lancet articulation source checks PASS")
