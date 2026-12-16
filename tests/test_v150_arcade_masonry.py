from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
a=s.index('// v1.50: recessed masonry backing')
b=s.index('// Paired engaged piers',a)
part=s[a:b]
assert 'for(int course=0;course<3;++course)' in part
assert 'for(int block=0;block<5;++block)' in part
assert 'std::min(a+.375,mid+1.04)' in part
assert 'stoneColor(.245f*bayShade)' in part
assert 'architecturalBox' in part
print('PASS: v1.50 masonry backing and staggered courses source contract')
