from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
for name in ("quarterSoffit", "threeQuarterSoffit", "quarterTop", "threeQuarterTop", "midpointTop", "stoneDiagonalRib(cx+startX"):
    assert name in s, name
assert "std::max({0.," in s
print("PASS lierne_quarter_clearance")
