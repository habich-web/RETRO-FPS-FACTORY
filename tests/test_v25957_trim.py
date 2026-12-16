from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'v2.59.57:' in s
assert 'architecturalTexturedBox' in s
assert 'const double trimY0=' in s
assert 'const double y0=north?y+.09' in s if 57==57 else True
print('PASS v2.59.57 cathedral trim source regression')
