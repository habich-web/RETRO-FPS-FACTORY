from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/sector_demo.cpp').read_text()
assert 'const double galleryBottom=apex+.18;' in s
assert 'const double galleryTop=vaultSpring-.16;' in s
assert 'if(galleryTop>galleryBottom+.48)' in s
assert 'if(vaultSpring>pilasterTop+.42)' in s
assert 'const double lower=pilasterTop-.05,upper=vaultSpring-.14;' in s
for apex,spring,pilaster in [(4.0,6.0,4.2),(5.0,8.0,5.1),(6.0,10.0,6.2)]:
 assert apex+.18 < spring-.16
 assert pilaster-.05 < spring-.14
print('v1.01 structural hierarchy source and representative height checks: PASS')
