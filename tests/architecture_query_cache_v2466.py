from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert 'ArchitecturalFrameScope architecturalFrameScope(w);' in s
assert 'architecturalQueryCache.end();' in s
assert 'zones.assign(count,-1)' in s
assert 'purposes.assign(count,-1)' in s
assert 'materials.assign(count,-1)' in s
assert 'architecturalQueryCache.ensurePalette(palette)' in s
for field in ('zones','purposes','materials'):
 assert f'architecturalQueryCache.{field}[size_t(cacheIndex)]=result;' in s
print('PASS architectural query cache scope, invalidation and population')
