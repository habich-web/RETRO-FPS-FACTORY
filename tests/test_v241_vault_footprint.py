from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
for expected in ['constexpr double ribFootprint=.105;', 'sector::locate(w,q+normal*ribFootprint)', 'sector::locate(w,q-normal*ribFootprint)', 'std::none_of(validPerimeterMidpoints.begin()', 'if(distinct)validPerimeterMidpoints.push_back(middle);']:
 assert expected in s,expected
print('PASS vault footprint and midpoint regression')
