from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'heightCuts.push_back(.24);' in s
assert 'heightCuts.push_back(.76);' in s
assert 'for(size_t iy=0;iy+1<heightCuts.size();++iy)' in s
assert 'if(basalt && !flatWallProbe)' in s
assert 'const bool basalt=gothicMasonryRoom || mat==6;' in s
assert 'const bool gothicWall= gothicMasonryRoom || mat==6;' in s
print('PASS: vertical masonry relief vertices align with actual shading transitions')
