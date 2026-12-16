from pathlib import Path
p=Path(__file__).resolve().parents[1]
s=(p/'engine/src/sector_demo.cpp').read_text().split('auto slopedVaultCourse=',1)[1].split('auto curvedVaultRib=',1)[0]
assert 'v2.193: seal both transverse ends' in s
assert 'for(int end=0;end<2;++end)' in s
assert 'const int left=end==0?0:3;' in s
assert 'const int right=end==0?1:2;' in s
assert s.count('glBegin(GL_QUADS);')==7 and s.count('glEnd();')==7
assert (p/'VERSION').read_text().strip()=='2.193.0'
print('PASS v193_soffit_caps')
