from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const double lowA=portal?lower-.012' in s
assert 'const double lowB=portal?lower-.012' in s
assert 'if(portal && (za<lower-.025 || zb<lower-.025))continue;' in s
assert 'const double uv0=boundaryLength*double(j)/edgeSegments*.5;' in s
assert 'const double uv1=boundaryLength*double(j+1)/edgeSegments*.5;' in s
assert 'std::max(boundary.lintel,std::max(ours,theirs))' in s
print('PASS v2188_vault_portal_skirts')
