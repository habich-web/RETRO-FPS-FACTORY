from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('// v2.269: an engaged pier')
b=s.index('// v2.114: articulated vault-support shafts',a)
section=s[a:b]
assert 'if(spring-base>.82)' in section
assert 'collar<3' in section
assert 'std::min(collarLow+.055,spring-.31)' in section
assert 'vaultBlock(pier-along*1.22,pier+along*1.22' in section
assert s.index('if(!vaultBlock(pier-along,pier+along,base,spring,cathedral::pierHalfDepth))')<a
print('PASS validated pier ashlar collars')
