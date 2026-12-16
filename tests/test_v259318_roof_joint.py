from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'v2.59.318: join the upper portal course' in s
assert 'constexpr double roofJointOverlap=.006' in s
assert 'courseBottom=lowerCeil-roofJointOverlap' in s
assert 'courseTop=upperCeil+roofJointOverlap' in s
assert 'if(!eitherVault && !r.outdoor && !adjacent.outdoor' in s
print('PASS: small upper-wall roof-joint overlap only on ordinary indoor transitions')
