"""v1.36 architecture visual checkpoint: verify invariants without pretending to render."""
from pathlib import Path
s= (Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
start=s.index("void drawMonumentalCathedral(")
end=s.index("// v1.37: coordinated vault/rib depth",start)
block=s[start:end]
assert "constexpr int kVaultTiles=36" in block
assert "vaultHeight(u,v)" in block
assert "glDisable(GL_CULL_FACE)" in block
assert "if(cullingWasEnabled)glEnable(GL_CULL_FACE)" in block
assert "lightPositions[4][2]" in block
assert "std::clamp" in block
assert "constexpr int kStoneCourses=12" in block
assert "glBegin(GL_QUADS)" in block and "glBegin(GL_LINES)" in block
assert "canDrawRoofAt" in s
print("PASS: cathedral visual checkpoint static invariants")
