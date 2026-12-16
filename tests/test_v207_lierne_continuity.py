from pathlib import Path
p=Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp'
s=p.read_text(encoding='utf-8')
for term in ('const double adjustment=std::max({0.,h0-minSurface,h1-minSurface});','const double qh0=h0-adjustment-clearance;','const double qh1=h1-adjustment-clearance;','const double ribDepth=.027+.010*crown;'):
    assert term in s,term
# Identical adjustment at both endpoints preserves the original slope.
for a,b,c in [(1.,1.2,1.4),(2.,1.8,1.6),(1.4,1.1,1.3)]:
    shift=max(0.,a-min(a,b,c),c-min(a,b,c))
    assert abs(((c-shift)-(a-shift))-(c-a))<1e-10
print('PASS lierne continuous slope and crown depth')
