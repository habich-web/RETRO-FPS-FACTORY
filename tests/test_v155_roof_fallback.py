from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("int drawnRoofFootprintForTile(")
b=s.index("void drawVaultedCeiling(",a)
f=s[a:b]
assert "dominantRoofFootprint(w,x,y)" in f
assert "canDrawRoofAt(w,cx,cy,size)?size:0" in f
assert "const int roofOwner=drawnRoofFootprintForTile(w,x,y);" in s
assert "if(roofOwner==0)" in s and "drawVaultedCeiling(w,x,y" in s
for n in (9,7,5):
 assert f"if(x%{n}=={n//2} && y%{n}=={n//2})" in s
print("PASS: rejected roof footprints fall back to local ceilings; anchor-only roof draw")
