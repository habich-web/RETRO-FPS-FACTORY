from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert 'v1.25: articulated impost transition' in s
assert 'for(int endpoint=-1;endpoint<=1;endpoint+=2)' in s
assert s.count('transitionShade')>=3
assert 'kInnerSegments=16' in s
print('PASS: arcade transition source checks')
