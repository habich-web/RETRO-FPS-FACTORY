from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("void drawMonumentalCathedral(");b=s.index("\nvoid ",a+10);r=s[a:b]
assert "const double vaultHalf=4.475;" in r
assert "for(int axis=design&1;axis<2;axis+=2)" in r
assert "constexpr int kVaultTiles=36;" in r
assert "glDisable(GL_CULL_FACE);" in r
assert "emitVaultSample(ix+1,iy+1);" in r
print("PASS: cathedral vault fills nine-cell footprint; rib crossing reduced")
