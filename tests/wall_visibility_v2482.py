from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
assert s.count("const bool wallHasExposedFace=!(wallWest&&wallEast&&wallNorth&&wallSouth);")==1
assert "if(gArchitectureDiagnosticMode!=2 && wallHasExposedFace){" in s
assert "if(wallHasExposedFace && (left||right)&&(top||bottom)){" in s
assert "if(wallHasExposedFace && ornamentalTilePotentiallyVisible){" in s
assert "drawCathedralPowerBays(w,x,y,combat.profile.palette,shade*sectorLight);" in s
assert "drawArchitecturalSuperstructure(w,x,y,combat.profile.palette,shade*sectorLight);" in s
assert "gArchitectureDiagnosticMode!=0 || geometryProbeMode()!=0 ||" in s
print("PASS: enclosed wall backing, chamfer, ornamental culling; structural and diagnostic preservation")
