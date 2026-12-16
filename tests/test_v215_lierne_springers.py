from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert 'v2.215: four dressed lierne springer collars' in s
assert 'constexpr double kCollarHalf=.073' in s
assert 'const double soffit=vaultHeight(px/vaultHalf,pz/vaultHalf)' in s
assert 'for(int layer=0;layer<3;++layer)' in s
print('PASS lierne springer collars')
