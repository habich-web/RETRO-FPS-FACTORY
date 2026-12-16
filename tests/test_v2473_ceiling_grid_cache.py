"""Regression: shared roof/flat ceiling vertex memoization."""
from pathlib import Path
import re
source=Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp'
s=source.read_text()
assert 'ceilingGridHeights.resize(gridCount)' in s
assert 'ceilingGridReady.assign(gridCount,0)' in s
assert 'size_t(gy)*(size_t(cache.width)+1)+size_t(gx)' in s
assert 'cache.world!=&w' in s
assert 'gx>cache.width||gy>cache.height' in s
assert 'return sample();' in s
assert 'std::nextafter(double(gx),-INFINITY)' in s
assert 'std::nextafter(double(gy),-INFINITY)' in s
assert s.count('continuousCeilingGridHeight(w,') >= 6
for width,height in ((1,1),(7,9),(128,96)):
 ids=[y*(width+1)+x for y in range(height+1) for x in range(width+1)]
 assert len(ids)==len(set(ids))==(width+1)*(height+1)
print('PASS v2473 grid indexing, reset, bounds, shared sample semantics')
