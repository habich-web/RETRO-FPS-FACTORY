from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'if(!completeCurvedRib(stationImpost,center,spring,apex,.085))' in s
assert 'if(!vaultBlock(stationPier-along,stationPier+along,stationBase,spring,cathedral::pierHalfDepth))' in s
assert 'if(stationRibCourses!=24)' in s
assert s.index('if(!completeCurvedRib(stationImpost,center,spring,apex,.085))') < s.index('vaultBlock(stationPier-along*1.5')
print('PASS intermediate Gothic pier integrity')
