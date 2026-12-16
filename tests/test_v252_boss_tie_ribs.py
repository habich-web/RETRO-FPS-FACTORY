from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'std::vector<sector::V> bossSupportMidpoints;' in s
assert 'bossSupportMidpoints.push_back(midpoint);' in s
assert 'bossTieRibsValid && reachableBossSupports>=2' in s
assert 'const unsigned tieCourses=curvedVaultRib(bossSupportMidpoints[tie],center,' in s
assert 'if(!completeCurvedRib(bossSupportMidpoints[tie],center,' in s
print('PASS boss tie ribs source regression')
