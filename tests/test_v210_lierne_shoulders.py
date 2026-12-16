from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert 'const auto safeSoffit=' in s
assert 'shoulder0-clearance-ribDepth-shoulderSlope*end0' in s
assert s.index('if(segmentLength<1e-7)continue;') < s.index('const double ux=vx/segmentLength')
print('PASS width-aware lierne soffit and safe normalization')
