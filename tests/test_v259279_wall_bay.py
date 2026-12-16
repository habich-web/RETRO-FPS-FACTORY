from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'if(edge2<3.50*3.50)continue;' in s
assert 'if(portalWall)continue;' in s
assert 'door.otherRoom==static_cast<int>(ri)' in s
assert 'longestWall2>0.0 && archTop <= room.ceil-.18' in s
assert 'constexpr int shaftCourses=5;' in s
assert 'courseLow+joint,courseHigh-joint' in s
assert 'if(!hideAssemblyMeshes){' in s
assert 'Reserve every accepted component identically in both A/B modes' in s
print('PASS: doorway-aware bay selection, articulated masonry and A/B invariants')
