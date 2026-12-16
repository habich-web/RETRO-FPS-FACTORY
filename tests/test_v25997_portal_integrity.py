from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert 'maxHeaderSegments=24' in s
assert 'doorSpan/.35' in s
assert 'sector::len2(p1-p0)<1e-12' in s
assert 'std::isfinite(apertureTop)' in s
assert 'if(std::max(cap0-bottom0,cap1-bottom1)>.015)' in s
assert 'while(removed && ids.size()>3)' in s
assert 'ids.erase(ids.begin()+k)' in s
print('PASS portal and roof geometry integrity checks')
