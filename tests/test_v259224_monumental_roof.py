from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'engine/src/sector_demo.cpp').read_text()
assert (r/'VERSION').read_text().strip()=='2.59.227'
assert 'SILHOUETTE-FIRST NAVE RECONSTRUCTION' in s
assert 'const auto closedVaultBeam=' in s
assert 'for(int arch=1;arch<=5;++arch)' in s
assert 'roofPoint(u,vv,depth)' in s
assert 'const bool crown=' in s
assert 'for(int bay=0;bay<majorBays;++bay)' in s
print('v2.59.224 monumental roof source assertions PASS')
