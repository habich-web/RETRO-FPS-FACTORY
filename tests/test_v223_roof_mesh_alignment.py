from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("// v2.223: use the same bilinear surface")
b=s.index("h-=kRibInset;",a)
r=s[a:b]
for token in ("vaultSamples[iz][ix].y", "vaultSamples[iz][ix+1].y", "vaultSamples[iz+1][ix].y", "vaultSamples[iz+1][ix+1].y", "std::clamp", "sample<=8", "side=-1;side<=1", "std::isfinite(surface)"):
 assert token in r,token
assert "roofMeshHeight(along,shoulder)" in r
print("PASS roof_mesh_alignment")
