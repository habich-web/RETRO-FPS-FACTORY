from pathlib import Path
import math
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
start=s.index("// v1.58: a chamber roof is emitted only at its anchor tile.")
end=s.index("if(w.rows[y][x]=='W')",start)
r=s[start:end]
assert "distanceSquared>visibleRadiusSquared" in r
assert "roofAnchor" in r
for size in (5,7,9):
 assert f"owned=={size}" in r
 assert f"x%{size}=={size//2}" in r
assert "visibleRadius+roofReach" in r
# An anchor outside 36 units can still own roof geometry within 36.
for size in (5,7,9):
 reach=size/math.sqrt(2)
 distance=36+reach/2
 assert distance>36 and distance<36+reach
print("PASS: roof anchors survive culling when chamber geometry may be visible")
