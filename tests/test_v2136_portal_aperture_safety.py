from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('// v2.136: Validate both sides'); b=s.index('// v2.59.292: bay stations',a)
p=s[a:b]
assert '!std::isfinite(edge.lintel)' in p and '!std::isfinite(reciprocalIt->lintel)' in p
assert 'hasLintel!=(reciprocalIt->lintel>0)' in p
assert 'if(!hasLintel)continue;' in p
assert 'std::max(edge.lintel,reciprocalIt->lintel)' in p
assert 'openingTop<=openingBottom+.5' in p  # v2.138 includes both sills
assert p.index('if(!hasLintel)continue;') < p.index('vaultBlock(edge.a,edge.b')
