from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'std::clamp(cathedral::profile(r.ceil,r.floor).elevation(u,vv),r.floor,r.ceil)' in s
assert 'const double high=std::min(r.ceil,other.ceil);' in s
assert 'if(reciprocal&&!r.outdoor&&!other.outdoor' in s
assert 'const int segments=16;' in s
assert 'wallQuad(p0,p1,bottom0,bottom1,high,high,1,art)' in s
print('Vault seam static checks passed')
