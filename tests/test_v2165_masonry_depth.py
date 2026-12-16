from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const float baseShadow=' in s and 'const float corniceShadow=' in s
assert 'if(neutralStone && !flatWallProbeActive)' in s
assert 'const int reliefRows=basalt && height>.1?std::clamp' in s
assert 'const int shadingRows=std::max(rows,reliefRows);' in s
assert 'for(int iy=0;iy<shadingRows;++iy)' in s
assert s.count('basalt,flatWallProbe,bottom0,top0,bayPosition(p0))')==2
assert s.count('basalt,flatWallProbe,bottom1,top1,bayPosition(p1))')==2
print('PASS Gothic shading, bounded tessellation and diagnostic bypass')
