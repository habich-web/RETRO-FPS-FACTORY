from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'sector::len2(springPoints.front()-springPoints.back())<.08*.08' in s
assert 'springPoints.pop_back();' in s
assert 'span2<.0025' in s and 'apex<=spring||halfWidth<=0.0)return 0u;' in s
print('PASS vault perimeter seam and rib preflight')
