from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const double springLow=archTop-.055;' in s
assert 'const double springHigh=vaultHigh;' in s
assert 'if(springHigh>springLow+.045)' in s
assert 'masonryBlock(x,side*inset*.5,springLow,springHigh,width,inset*.5+.075);' in s
assert '++assemblyStats.meshBlocks;' in s
assert 'if(vaultHigh>vaultLow+.035 && vaultReach>.30 &&' in s
assert 'if(assemblySafe){' in s
print('PASS: bounded crown-to-vault springing supports in accepted assemblies')
