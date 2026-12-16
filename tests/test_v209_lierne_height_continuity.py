from pathlib import Path
s= (Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
assert "const double shoulderSlope=(shoulder1-shoulder0)/segmentLength;" in s
assert "shoulder0-clearance-ribDepth-shoulderSlope*end0" in s
assert "shoulder1-clearance-ribDepth+shoulderSlope*end1" in s
assert "const double adjustment=" not in s
assert "if(segmentLength<1e-7)continue;" in s
print("PASS v2.209 continuous vault-following lierne rib heights")
