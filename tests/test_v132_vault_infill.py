from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("// v1.32: continuous chamber-scale vault soffit")
b=s.index("// v1.37: coordinated vault/rib depth",a)
t=s[a:b]
assert "kVaultTiles=36" in t and "vaultHeight(u,v)" in t
assert "glBegin(GL_QUADS)" in t and "glEnd();" in t
assert "glIsEnabled(GL_CULL_FACE)" in t and "if(cullingWasEnabled)glEnable(GL_CULL_FACE)" in t
assert "No collision surfaces" in t
print("PASS: continuous vaulted soffit and GL cull-state restoration")
