from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
assert "cachedRoofOwnership.assign" in s
assert "const auto& resolvedRoof=cachedRoofOwnership" in s
assert "if(!roofCacheHit)" in s
assert "cachedRoofWorld==&w" in s
assert "cachedRoofWidth==roofWidth" in s
assert "cachedRoofHeight==roofHeight" in s
assert "roofFingerprint^=ch" in s
assert "roofFingerprint^=255u" in s
assert "canDrawRoofAt(w,cx,cy,size)" in s
assert "for(int size : {9,7,5})" in s
assert "if(overlaps)continue" in s
assert (Path(__file__).resolve().parents[1]/"VERSION").read_text().strip()=="2.469.0"
print("PASS roof ownership cache source regression")
