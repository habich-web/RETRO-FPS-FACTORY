from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
s=(ROOT/'engine/src/sector_demo.cpp').read_text()
assert 'if(room.walls.size()<4)continue;' in s
assert 'const unsigned family=(ri%2!=0 || ri%4==2)?2u:variation%5;' in s
assert 'archTop <= room.ceil-.18' in s
assert 'architecture::invalidOverlap(piece,existing,.20)' in s
assert 'if(dx*dx+dy*dy<(2.25+piece.radius)*(2.25+piece.radius))' in s
assert 'if(!hideAssemblyMeshes)' in s
assert 'Reserve every accepted component identically in both A/B modes' in s
print('PASS: room coverage expanded with doorway, wall, ceiling, neighbor and A/B guards retained')
