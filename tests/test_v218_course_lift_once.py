from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert 'const double adjustedTop0=top0-safeCourseLift;' in s
assert 'const double adjustedTop1=top1-safeCourseLift;' in s
assert 'safeCourseLift-safeCorrection' not in s
assert 'courseLift=std::max(courseLift,h0*(1.-t)+h1*t-surface);' in s
assert 'if(!std::isfinite(adjustedTop0)||!std::isfinite(adjustedTop1))continue;' in s
print('PASS v218 shared course lift')
