from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const int stoneRelief=!metal ? (seam?-12:(bevel?11:(stoneFace?3:0))) : 0;' in s
assert 'const int stoneR=metal?113:110, stoneG=metal?83:105, stoneB=metal?46:109;' in s
assert 'if(neutralStone)green=std::min(green,red*1.04f+.015f);' in s
assert 'const bool basalt=gothicMasonryRoom || mat==6;' in s
print('v2.154 masonry relief source regression PASS')
