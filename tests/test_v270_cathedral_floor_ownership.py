from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
start=s.index('void surface(')
end=s.index('std::vector<int> ids;',start)
section=s[start:end]
assert 'const bool gothicFloor=!ceiling && !r.outdoor && ((r.kind>=72 && r.kind<=79)||thresholdMasonry);' in section
assert 'gothicFloor?(r.kind%3==0?art.cathedralFloorAlt:art.cathedralFloor)' in section
assert 'gothicCeiling?art.basalt' in section
print('PASS: Gothic rooms use dedicated cathedral floor and ceiling textures')
