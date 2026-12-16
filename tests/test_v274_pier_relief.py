from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert s.count('v2.274:')==2
assert 'if(spring-base>.92)' in s
assert 'if(spring-stationBase>.92)' in s
assert 'vaultBlock(pier-along*.12,pier+along*.12,filletLow,filletHigh,.055)' in s
assert 'vaultBlock(stationPier-along*.12,stationPier+along*.12,filletLow,filletHigh,.055)' in s
print('PASS v274 pier relief')
