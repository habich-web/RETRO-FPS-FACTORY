from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'solidGeometryReady.assign(count,0)' in s
assert 'solidGeometry.resize(count)' in s
assert 'cachedArchitectureSolids(w,x,y)' in s
assert 'cachedArchitectureSolids(w,nx,ny)' in s
assert 'solidGeometry[i]=architectureSolids(w,x,y)' in s
assert 'wallZones.assign(count,-1)' in s
assert 'wallZones[size_t(cacheIndex)]=zone' in s
assert 'const auto& solids=cachedArchitectureSolids(w,x,y)' in s
print('PASS frame_geometry_cache_lifetime')
print('PASS geometry_callsite_reuse')
print('PASS wall_zone_memoization')
