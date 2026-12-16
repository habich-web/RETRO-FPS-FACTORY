from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
a=s.index('// v1.48: monumental pointed arcade rhythm')
b=s.index('// v1.32: continuous chamber-scale vault soffit.',a)
piece=s[a:b]
assert 'kArcadeSegments=12' in piece
assert 'for(int side=0;side<4;++side)' in piece
assert 'for(int bay=-1;bay<=1;++bay)' in piece
assert 'for(int half=-1;half<=1;half+=2)' in piece
assert 'kBayPitch' in piece and 'architecturalBox' in piece
assert 'collision geometry' in piece
print('PASS: v1.48 monumental arcade geometry contracts')
