from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("// v1.47: coordinated Gothic clerestory")
b=s.index("// v1.32: continuous chamber-scale vault soffit.",a)
r=s[a:b]
assert "v1.49: relocate arcade crowns" in r
assert ".782" in r and ".675+.075*" in r
assert ".758" in r and ".816+.028*t0" in r
assert "kArcadeSegments=12" in r and "kLancetWall=3.86" in r
print("PASS: cathedral facade geometry source contract")
