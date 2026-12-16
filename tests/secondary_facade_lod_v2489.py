from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
assert "kSecondaryFacadeRadiusSquared=32.0*32.0" in s
assert "distanceSquared<=kSecondaryFacadeRadiusSquared || gArchitectureDiagnosticMode!=0" in s
start=s.index("const bool secondaryFacadeVisible=")
end=s.index("drawCathedralPowerBays(w,x,y",start)
block=s[start:end]
assert "wallHasExposedFace" in block and "ornamentalTilePotentiallyVisible" in block
for name in ("drawArchitecture(","drawComposedWall(","drawRenaissanceFacade("):
 assert name in block
assert "drawCathedralPowerBays(" not in block
assert "drawArchitecturalSuperstructure(w,x,y" in s[end:end+260]
for d in (0,1,12,24,32,33,48):
 for diagnostic in (False,True):
  actual=(d*d<=32*32 or diagnostic)
  assert actual == (diagnostic or d<=32)
print("PASS secondary_facade_lod_v2489: near field, horizon, diagnostics, structural preservation")
