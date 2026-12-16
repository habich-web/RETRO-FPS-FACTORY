from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'completeCurvedRib(from,center,spring+.012,apex-.205,.052)' in s
assert 'shadowCourses=curvedVaultRib(from,center,' in s
assert 'if(shadowCourses==24)ribs+=shadowCourses;' in s
assert 'if(tieCourses==24)' in s
print('PASS layered Gothic tie rib source checks')
