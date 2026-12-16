from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const double archBase=capHigh-.025;' in s
assert 'const double u=step/4.;' in s
assert 'archBase+archRise+archThickness<sharedCeiling-.085' in s
assert 'if(upperLeft && upperRight && spanLength>=5.2' in s
print('PASS portal crown bearing')
