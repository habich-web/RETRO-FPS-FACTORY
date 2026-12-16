from pathlib import Path
import math
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'ownershipSamples=std::clamp(' in s
assert 'std::ceil(span/.45)' in s
assert 'sample<ownershipSamples' in s
assert 'sector::locate(w,q)!=static_cast<int>(roomIndex)' in s
assert 'ridge+.015>=apex' in s
for span in (2.,2.5,5.,10.,15.):
 n=max(8,min(48,math.ceil(span/.45)))
 assert span/n<=.46
 assert 8<=n<=48
 assert all(0<i/n<1 for i in range(1,n))
print('PASS v2.143 bounded perimeter-rib room-ownership sampling')
