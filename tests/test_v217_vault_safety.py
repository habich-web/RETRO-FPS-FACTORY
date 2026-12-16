from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert 'std::isfinite(correction)' in s
assert 'std::isfinite(courseLift)' in s
assert 'std::isfinite(adjustedTop0)' in s
assert 'const double y0=soffit+.004+layer*.016;' in s
print('PASS v217 vault safety')
