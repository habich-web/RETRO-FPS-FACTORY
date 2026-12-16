from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('std::vector<unsigned char> cathedralSurface(bool metal)')
b=s.index('std::vector<unsigned char> cathedralFloorSurface',a)
material=s[a:b]
assert 'const bool stoneFace=!metal' in material
assert 'const bool hairline=stoneFace' in material
assert 'const bool dressedEdge=stoneFace' in material
assert 'const bool mineralVein=stoneFace' in material
assert 'const bool chiselMark=stoneFace' in material
assert 'if(!metal){' in material
assert 'cathedralTexture(false)' in s
assert 'const bool basalt=gothicMasonryRoom || mat==6' in s
print('v2.152 dressed basalt source regression PASS')
