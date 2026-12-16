from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
assert "std::vector<unsigned char> resolvedRoof" in s
assert "for(int size : {9,7,5})" in s
assert "if(!canDrawRoofAt(w,cx,cy,size))continue;" in s
assert "const int roofOwner=resolvedRoof[static_cast<size_t>(y)*roofWidth+x];" in s
assert "const int roofOwner=drawnRoofFootprintForTile(w,x,y);" not in s
assert "galleryClear=eligibleRoofAnchor" not in s
assert "drawDoorPortal(w,x,y);" in s
print("PASS: roof cache is per-pass and gallery dead branch removed")
