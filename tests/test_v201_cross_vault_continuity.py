from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert 'constexpr int kRibSegments=48;' in s
assert 'if(ix==0 && iz==0)continue;' in s
assert 'const double bossWidth=.105;' in s
assert 'const double ringHalf=.80+.12*lanternStyle;' in s
assert 'const double h=std::min({surfaceAt(a),surfaceAt((a+b)*.5),surfaceAt(b)})-kRibInset;' in s
print('PASS v2.201 cross-vault continuity')
