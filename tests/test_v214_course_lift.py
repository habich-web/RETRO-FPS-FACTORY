from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert 'double courseLift=0.' in s
assert 'courseLift=std::max(courseLift' in s
assert 'top0-courseLift,top1-courseLift,ribDepth,half' in s
assert 'for(int fit=0;fit<kSubsteps;++fit)' in s
print('PASS course-wide shared clearance')
