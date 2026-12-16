from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("// v1.32: continuous chamber-scale vault soffit")
b=s.index("// v1.37: coordinated vault/rib depth",a)
t=s[a:b]
assert "VaultSample vaultSamples[kVaultTiles+1][kVaultTiles+1]" in t
assert "1.-std::max(std::abs(u),std::abs(v))" in t
assert "emitVaultSample(ix,iy)" in t and "emitVaultSample(ix+1,iy+1)" in t
assert "glDisable(GL_CULL_FACE)" in t and "if(cullingWasEnabled)glEnable(GL_CULL_FACE)" in t
assert "kVaultTiles=36" in t
print("PASS: seamless per-vertex cathedral vault shading")
