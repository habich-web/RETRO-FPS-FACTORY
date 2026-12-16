from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const double centerU=side==0 ? .19+step*.075 : .81-step*.075;' in s
assert 'const double halfWidth=.0525;' in s
assert 'const double archRise=std::min(.25,availableSpandrel*.16);' in s
assert 'const double archThickness=std::min(.105,availableSpandrel*.085);' in s
assert 'if(upperLeft && upperRight && spanLength>=5.2' in s
print('PASS connected portal crown geometry source')
