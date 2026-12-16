from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
section=s.split('auto slopedVaultCourse=',1)[1].split('auto curvedVaultRib=',1)[0]
assert 'const sector::V corners[4]={a+n,a-n,b-n,b+n};' in section
assert 'heights[1]-thickness' in section and 'heights[2]-thickness' in section
assert 'const sector::V ridgeN=n*(.27);' in section
assert 'constexpr double ridgeRise=.028;' in section
assert 'heights[i]+ridgeRise' in section
assert 'glEnd();return true;' in section
assert 'const double apex=vaultRoom.ceil-.72;' in s
print('PASS v2189_vault_course_masonry')
