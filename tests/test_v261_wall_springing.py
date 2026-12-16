from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('if(!vaultBlock(pier-along,pier+along,base,spring,cathedral::pierHalfDepth))')
b=s.index('springPoints.push_back(impost)',a)
assert 'continue;' in s[a:b]
assert '++roomVaultPiers;' in s[a:b]
assert a < s.index('curvedVaultRib(impost,center,spring,apex,.09)',a) < b
print('PASS load-bearing wall springing gate')
