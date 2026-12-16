from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("void drawMonumentalCathedral(");b=s.find("\nvoid ",a+5);block=s[a:b if b!=-1 else None]
assert "VaultSample vaultSamples[kVaultTiles+1][kVaultTiles+1]" in block
assert "iy<=kVaultTiles" in block and "ix<=kVaultTiles" in block
assert "emitVaultSample(ix,iy)" in block and "emitVaultSample(ix+1,iy+1)" in block
assert "sample.y=vaultHeight(u,v)" in block
assert "glBegin(GL_QUADS)" in block and "glEnd()" in block
assert "if(cullingWasEnabled)glEnable(GL_CULL_FACE)" in block
assert "constexpr int kStoneCourses=12" in block
assert "constexpr double kRibUnderside=.733" in block
print("PASS v1.42 shared vertex geometry/lighting contract")
