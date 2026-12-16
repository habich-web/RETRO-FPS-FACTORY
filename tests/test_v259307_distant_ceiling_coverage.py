from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'constexpr double ceilingCoverageRadius=visibleRadius+9.0;' in s
assert 'owned==0 && !outdoor(w,x,y) && !w.solid(x,y)' in s
assert 'distanceSquared<=ceilingCoverageRadius*ceilingCoverageRadius' in s
assert s.index('if(owned==0 && !outdoor(w,x,y) && !w.solid(x,y)') < s.index('if(!roofAnchor || !roofFootprintVisible)continue;')
assert 'continuousCeilingGridHeight(w,x+1,y+1)' in s
print('PASS: distant ordinary ceiling coverage preserves outdoor and solid exclusions')
