from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'for(int course=1;course<=3;++course)' in s
assert 'const double shaftHeight=colonetteHigh-colonetteLow;' in s
assert 'if(shaftPlaced){' in s
assert 'courseZ-collarHalfHeight,courseZ+collarHalfHeight,.12' in s
print('PASS clustered shaft courses')
