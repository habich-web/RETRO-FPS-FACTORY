from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const double spring=std::max(vaultRoom.floorAt(center)+2.65,apex-1.90);' in s
assert 'const double proportionalRise=std::clamp(span*.16,.72,1.65);' in s
assert 'const double availableRise=apex-spring-.12;' in s
assert 'apex-1.25' not in s.split('const double spring=')[1].split(';')[0]
print('PASS proportional arch vertical clearance')
