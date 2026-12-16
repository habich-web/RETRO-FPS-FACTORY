from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/sector_demo.cpp').read_text()
assert 'unsigned rejectedRoofTriangles=0;' in s
assert 'sgn*signedArea>1e-10' in s
assert 'std::isfinite(zAt(a))' in s
assert 'ADAPTIVE_VAULT_TRIANGLE_AUDIT:' in s
assert 'if(ids.size()==3)' in s and 'if(!subdivide(a,b,c))' in s
print('PASS adaptive roof triangle audit')
