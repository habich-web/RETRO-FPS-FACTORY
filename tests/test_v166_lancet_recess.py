from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
a=s.index('void drawMonumentalCathedral(');b=s.index('\nvoid ',a+10);r=s[a:b]
assert 'v1.66: deep, dark stone reveal' in r
assert 'const double recessDepth=depth+outward*.067;' in r
assert 'for(int jamb=-1;jamb<=1;jamb+=2)' in r
assert 'stoneColor(.19f*brightness)' in r
assert 'stoneColor(.24f*brightness)' in r
assert r.index('const double recessDepth=depth+outward*.067;')<r.index('windowLitStone(.22f*brightness,amber,.12f)')
print('PASS: dark lancet reveal, jamb and head detail behind glass')
