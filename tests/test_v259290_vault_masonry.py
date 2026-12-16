from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const float shade=(courseIndex%4==0)?1.10f' in s
assert 'slopedVaultCourse(a,b,h0,h1,halfWidth,k)' in s
assert 'roomVaultRejectedRays' in s
assert 'sector::locate(w,q)!=static_cast<int>(roomIndex))safeRay=false' in s
assert 'if(z+.14>sharedCeiling-.12)continue;' in s
assert 'rejected_midpoint_rays=%u' in s
print('PASS v2.59.290 masonry and room-containment source contracts')
