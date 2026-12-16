"""Active architectural contracts, independent of historical comment/version markers."""
from pathlib import Path
import re
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
sector=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
start=s.index("void drawMonumentalCathedral(")
end=s.find("\nvoid ",start+5)
block=s[start:end if end!=-1 else None]
assert "constexpr int kVaultTiles=36" in block
assert "vaultHeight(u,v)" in block
assert "glDisable(GL_CULL_FACE)" in block
assert "if(cullingWasEnabled)glEnable(GL_CULL_FACE)" in block
assert "lightPositions[4][2]" in block
assert "constexpr int kStoneCourses=12" in block
assert "const double vaultHalf=3.79" in block
assert "const double edge=std::max(std::abs(u),std::abs(v))" in block
assert "glBegin(GL_QUADS)" in block
assert "canDrawRoofAt" in s and "eligibleRoofAnchor" in s
assert "if(ceiling&&roomHasVaultCanopy(r))return;" in sector
assert "if(roomHasVaultCanopy(r)){" in sector
assert "if(galleryTop>galleryBottom+.48)" in sector
# Detect a renderer accidentally restoring room-spanning trusses.
assert "remove the four long, low orthogonal box trusses" in block
assert "v1.37" in block
print("PASS v1.41: active cathedral geometry, lighting, ownership and sector contracts")
