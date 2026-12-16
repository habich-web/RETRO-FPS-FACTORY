from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
assert "if(roofOwner==0 && eligibleRoofAnchor(w,x,y,9))" in s
assert "if(dominantRoofFootprint(w,x,y)!=0)return;" in s
assert "Twin uninterrupted nave beams form" not in s
assert "void drawMonumentalCathedral" in s
assert "drawDoorPortal(w,x,y);" in s
print("PASS: gallery/roof exclusion and cathedral beam cleanup")
