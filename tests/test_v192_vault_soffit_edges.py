from pathlib import Path
p=Path(__file__).resolve().parents[1]
s=(p/'engine/src/sector_demo.cpp').read_text().split('auto slopedVaultCourse=',1)[1].split('auto curvedVaultRib=',1)[0]
assert 'for(int edgeIndex=1;edgeIndex<4;edgeIndex+=2)' in s
assert 'for(int edgeIndex=0;edgeIndex<4;edgeIndex+=2)' not in s
assert 'constexpr double arrisWidth=.10;' in s
assert 'constexpr double arrisDrop=.016;' in s
assert 'constexpr double jointDepth=.009;' in s
assert s.count('glBegin(GL_QUADS);')==6 and s.count('glEnd();')==6
assert (p/'VERSION').read_text().strip()=='2.192.0'
print('PASS v192_vault_soffit_edges')
