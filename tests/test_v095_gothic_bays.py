from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert s.count("v0.95: stepped three-dimensional lancet surround")==1
assert "if(wall.neighbor>=0)continue;" in s
for name in ("revealFront", "revealBack", "revealHalf", "frameWidth", "revealTop>revealBase+.55"):
    assert name in s
assert "cathedral::bays(length)" in s
print("v0.95 source geometry assertions: PASS")
