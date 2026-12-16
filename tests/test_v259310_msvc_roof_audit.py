from pathlib import Path
s= (Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
assert "const bool withinNearRadius=d2<=visibleRadiusSquared;" in s
assert "const bool near=d2<=visibleRadiusSquared;" not in s
assert 'solid?"solid":withinNearRadius?' in s
assert "else if(withinNearRadius){" in s
assert "ROOF_TILE_SUMMARY:" in s
print("PASS: MSVC-safe roof audit radius identifier and preserved diagnostic branches")
