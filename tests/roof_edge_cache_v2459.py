from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
a=s[s.index('   // v2.459: Resolve corridor-facing roof edges'):s.index('   const bool localCeilingCandidate=',s.index('   // v2.459: Resolve corridor-facing roof edges'))]
assert a.count('isRoofCorridor(x-1,y)')==1
assert a.count('isRoofCorridor(x+1,y)')==1
assert a.count('isRoofCorridor(x,y-1)')==1
assert a.count('isRoofCorridor(x,y+1)')==1
for v in ('roofEdgeW','roofEdgeE','roofEdgeN','roofEdgeS'): assert a.count(v)>10
for name in ('corridorEdge','corridorAt','unroofed'): assert 'auto '+name+'=' not in a
print('PASS roof-edge shared adjacency and no repeated lambdas')
