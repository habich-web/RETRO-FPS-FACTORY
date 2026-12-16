from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('// v2.133: Roof transition masonry')
b=s.index('// v2.59.292: bay stations',a)
p=s[a:b]
assert 'std::isfinite(edge.a.x)' in p and 'std::isfinite(edge.b.y)' in p
assert 'std::isfinite(edge.sill)' in p and 'std::isfinite(reciprocalIt->sill)' in p
assert 'std::abs(edge.sill-reciprocalIt->sill)>.04' in p
assert p.index('std::abs(edge.sill-reciprocalIt->sill)>.04')<p.index('vaultBlock(edge.a,edge.b')
print('PASS portal span and sill integrity')
