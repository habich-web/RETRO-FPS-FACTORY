from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'if(crownCourses==8){' in s
assert 'vaultBlock(edge.a+span*.455,' in s
assert 'edge.a+span*.545,' in s
assert 'if(crownKey)++roomVaultPointedCrowns;' in s
assert 'if(upperLeft && upperRight && spanLength>=5.2' in s
print('PASS crown apex closure')
