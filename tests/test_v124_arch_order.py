from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert 'kInnerSegments=16' in s
assert 'const double inset=(fixed<0?.115:-.115);' in s
assert 'kArchSegments=12' in s
assert 'drawMonumentalArcade' in s
print('PASS: double-order Gothic arch source checks')
