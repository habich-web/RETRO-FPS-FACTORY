from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'double top0,double top1,double thickness,double halfWidth' in s
assert 'const double qh0=std::min(h0,hm)-clearance;' in s
assert 'const double qh1=std::min(h1,hm)-clearance;' in s
assert 'qh0,qh1,.027,half' in s
assert 'constexpr int kSubsteps=3;' in s
print('PASS v2.206 sloped lierne source checks')
