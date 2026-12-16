from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('// v2.133: Roof transition masonry');b=s.index('// v2.59.292: bay stations',a)
s=s[a:b]
assert 'if(roomIndex>=static_cast<size_t>(edge.neighbor))continue;' in s
assert 'std::find_if(adjacent.walls.begin()' in s
assert 'if(reciprocalIt==adjacent.walls.end())continue;' in s
assert 'std::abs(edge.lintel-reciprocalIt->lintel)>.04' in s
assert s.index('if(roomIndex>=')<s.index('vaultBlock(edge.a,edge.b')
print('PASS single-owner reciprocal portal transition')
