from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const double stationHeight=spring-stationBase;' in s
assert 'stationPier-along*1.22,stationPier+along*1.22' in s
assert 'if(lowerFlute && upperEnd>upperStart+.04)' in s
assert 'if(lowerFlute && spring-.51>shaftMid+.025+.04)' in s
print('PASS v272 pier continuity')
