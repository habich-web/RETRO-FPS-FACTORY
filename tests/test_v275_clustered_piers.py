from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert s.count('const double colonetteHigh=spring-.52;')==2
assert 'const sector::V shaft=pier+along*(side*.78);' in s
assert 'const sector::V shaft=stationPier+along*(side*.78);' in s
assert s.count('colonetteHigh>colonetteLow+.12')==2
print('PASS clustered gothic piers')
