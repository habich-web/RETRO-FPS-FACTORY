from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert "v0.84: structural springer" in s
assert "if(wall.neighbor>=0)continue" in s
assert "const double crownZ=std::min(r.ceil-.12,springZ+.62)" in s
print("PASS: springer source invariants")
