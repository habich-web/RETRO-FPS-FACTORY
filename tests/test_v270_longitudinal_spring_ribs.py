from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'two profile-conforming longitudinal spring ribs' in s
assert 'const double lane=side*.62;' in s
assert 'roofPoint(lane-.018,v0,.065)' in s
assert 'roofPoint(lane+.018,v1,.065)' in s
assert s.index('two profile-conforming longitudinal spring ribs') < s.index('A single narrow ridge accent')
print('PASS longitudinal spring ribs source contract')
