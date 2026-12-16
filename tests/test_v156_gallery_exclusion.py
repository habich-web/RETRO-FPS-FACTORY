from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("// v1.56: a rejected cathedral roof")
b=s.index("drawDoorPortal(w,x,y);",a)
r=s[a:b]
assert "galleryClear=eligibleRoofAnchor(w,x,y,9)" in r
assert "dominantRoofFootprint(w,x+gx,y+gy)!=0" in r
assert "if(roofOwner==0 && galleryClear)" in r
assert "drawSuspendedGallery(w,x,y" in r
assert "if(roofOwner==0 && eligibleRoofAnchor(w,x,y,9))" not in s
print("PASS: gallery cannot occupy rejected cathedral roof footprint")
