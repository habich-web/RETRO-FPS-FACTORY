from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
start=s.index('const bool hasLintel=edge.lintel>0;')
full=s.index('if(!hasLintel){',start)
assert 'std::abs(edge.sill-reciprocalIt->sill)>.04' in s[start:full]
assert 'std::max({vaultRoom.floor,adjacent.floor,edge.sill,reciprocalIt->sill})' in s[full:full+1800]
assert 'ceilingStep<=.55' in s[full:full+1800]
assert s.count('std::abs(edge.sill-reciprocalIt->sill)>.04')==1
print('PASS v2.162 shared sill and roof-seam safety')
