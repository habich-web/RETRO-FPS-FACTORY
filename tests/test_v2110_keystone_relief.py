from pathlib import Path
s=Path('engine/src/sector_demo.cpp').read_text()
assert 'v2.110: Raised keystone and nested Gothic quatrefoil' in s
assert 'if(half>.65 && apex>shoulder+.65 && std::isfinite(apex))' in s
assert 'const sector::V boss=center+inward*.585;' in s
assert 'for(int l=0;l<4;++l)' in s
assert 'if(wall.neighbor>=0 || isDoorWall(index,wi,doors))continue;' in s
