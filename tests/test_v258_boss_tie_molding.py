from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'if(tieCourses==24){' in s
assert 'completeCurvedRib(from,center,spring+.035,apex-.165,.05)' in s
assert 'const unsigned beadCourses=curvedVaultRib(from,center,' in s
assert 'if(beadCourses==24)ribs+=beadCourses;' in s
assert 'if(completedTieRuns>=2)' in s
print('PASS v258 carved vault tie molding')
