from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'double bayU=0.5' in s
assert 'const float edgeShadow=1.f-.095f*' in s
assert 'baseShadow*corniceShadow*edgeShadow' in s
assert 'const auto bayPosition=' in s
assert 'along/4.0-std::floor(along/4.0)' in s
assert s.count('bayPosition(p0)')==2 and s.count('bayPosition(p1)')==2
assert 'std::clamp(int(std::ceil(length/1.0)),1,32)' in s
assert 'if(neutralStone && !flatWallProbeActive)' in s
print('PASS v2.170 deterministic Gothic wall bay relief and bounded subdivision')
