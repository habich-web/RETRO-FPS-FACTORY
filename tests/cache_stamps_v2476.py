from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
for name in ('zoneReady','purposeReady','materialReady','wallZoneReady','lintelReady'):
 assert f'std::vector<std::uint32_t>' in s and name in s
 assert s.count(name)>=4,(name,s.count(name))
for name in ('zones','purposes','materials','portalLintels','wallZones'):
 assert f'std::fill({name}.begin()' not in s,name
assert 'if(++frameEpoch==0)' in s
assert 'if(++paletteEpoch==0)' in s
assert 'if(dimensionsChanged)' in s
print('PASS: stamped architectural caches, frame/palette rollover and dimension invalidation')
