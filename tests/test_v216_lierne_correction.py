from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert 'const double correction=std::max({0.,' in s
assert 'top0-courseLift-correction,top1-courseLift-correction,ribDepth,half);' in s
print('PASS applied_lierne_clearance_correction')
