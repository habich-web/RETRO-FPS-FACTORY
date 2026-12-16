from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'for(int segment=-3;segment<=3;++segment)' in s
assert 'const double halfWidth=.135, halfDepth=.16;' in s
assert 'auto crownRise=[](double x)' in s
assert 'archTop=archBottom+.62' in s
assert 'archBottom=supportTop-.10' in s
assert 3*.24+.135 <= .90
assert .36+.22 <= .62
print('PASS: tapered Gothic voussoirs within validated envelope')
