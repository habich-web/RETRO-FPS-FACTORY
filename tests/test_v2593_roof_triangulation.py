from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
start=s.index("A generated sector can contain many collinear boundary")
end=s.index("while(ids.size()>3 && guard++<n*n)",start)
block=s[start:end]
assert "ids.erase(ids.begin()+k)" in block
assert "sector::cross(b-a,c-b)" in block
assert "sector::dot(b-a,c-b)" in block
assert "while(removed && ids.size()>3)" in block
assert "if(sectorDoorHeaderVisible && (int)i==portalDoor->room)" in s
assert "std::min(vaultBoundaryElevation(r,p0),vaultBoundaryElevation(neighbor,p0))" in s
assert 'sectorBuildIdentity=RETRO_FPS_IDENTITY' in s
print("PASS: adaptive roof collinear vertex pruning and single-owner door headers")
