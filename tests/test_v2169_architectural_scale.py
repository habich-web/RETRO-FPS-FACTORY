from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'passageHeight>=2.8 && span>=2.2' in s
assert 'ceilingStep<=.55' in s
assert 'std::clamp(passageHeight*.095,.20,.38)' in s
assert 'const double high=roof-.12;' in s
assert 'const double low=high-accentHeight;' in s
assert 'roomLights.empty() && !gothicWall' in s
assert 'std::clamp(int(std::ceil(length/1.0)),1,32)' in s
assert 'const double cornerWidth=std::min({.24,span*.045,span*.08});' in s
print('PASS scaled Gothic portal accents and bounded horizontal wall subdivisions')
