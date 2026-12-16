from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert "v0.86: Remove the old diagonal groin ribbons" in s
assert "Reinforced diagonal groins sit just beneath the canopy" not in s
assert "const auto edgePoint=" in s
assert "const double za=elevation(" in s
assert "1.35/(1.+.20*" in s
assert "const int segments=16" in s
print("PASS: cathedral structural source regression assertions")
