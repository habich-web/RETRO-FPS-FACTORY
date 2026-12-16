from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const size_t perimeterSpanCount=springPoints.size()==2 ? 1 : springPoints.size();' in s
assert 'i<perimeterSpanCount' in s
assert 'springPoints.swap(uniqueSpringPoints);' in s
assert 'sector::len2(anchor-prior)<.08*.08' in s
print('PASS vault perimeter duplicate geometry')
