from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
a=s.index('void drawVaultedCeiling('); b=s.index('void drawGrandRoofSpan(',a)
f=s[a:b]
assert 'const int segments=20' in f
assert 'for(int axis=0;axis<2;++axis)' in f
assert 'const auto ribHeight' in f
assert 'springers' in f
assert 'architecturalBox(x+.449' in f
assert 'w.rows[y][x]' in f
print('PASS v1.17 decorative vault geometry static checks')
