from pathlib import Path
import math
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('// v2.133: Roof transition masonry');b=s.index('// v2.59.292: bay stations',a);p=s[a:b]
assert 'reciprocalCount!=1' in p
assert 'std::count_if(adjacent.walls.begin(),adjacent.walls.end()' in p
assert 'std::max({sharedFloor,edge.sill,reciprocalIt->sill})' in p
assert 'openingTop<=openingBottom+.5' in p
assert p.index('reciprocalCount!=1') < p.index('vaultBlock(edge.a,edge.b')
assert p.index('openingTop<=openingBottom+.5') < p.index('vaultBlock(edge.a,edge.b')
def valid(floor,sill,top,ceiling):
 bottom=max(floor,sill)
 return all(map(math.isfinite,(floor,sill,top,ceiling))) and top>bottom+.5 and ceiling-top>=.75
assert valid(0,0,2,4)
assert not valid(0,2.2,2.5,4)
assert not valid(0,0,2,2.5)
assert not valid(0,float('nan'),2,4)
print('PASS unique reciprocal ownership and aperture geometry')
