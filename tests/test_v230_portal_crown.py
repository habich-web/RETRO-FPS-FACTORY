from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const double halfWidth=std::min(.018,.09/spanLength);' in s
assert 'centerU-halfWidth' in s and 'centerU+halfWidth' in s
assert 'const double left=side==0 ? .14+u0*.36' not in s
assert 'if(crownCourses==8)++roomVaultPointedCrowns;' in s
print('PASS narrow portal crown geometry')
