from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert s.count('// v2.268:')==2
assert 'if(spring-base>.48)' in s
assert 'if(spring-stationBase>.48)' in s
assert 'vaultBlock(pier-along*1.55,pier+along*1.55,spring-.47,spring-.425,.195)' in s
assert 'vaultBlock(stationPier-along*1.55,stationPier+along*1.55,spring-.47,spring-.425,.195)' in s
print('PASS spring corbel placement regression')
