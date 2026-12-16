from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'v2.279: three height-proportional ashlar courses' in s
assert s.count('const double shaftHeight=colonetteHigh-colonetteLow;')==2
assert s.count('const double revealBottom=')==2
assert 'if(spring-base>.95)' in s and 'if(spring-stationBase>.95)' in s
assert 'if(shaftPlaced){' in s
print('PASS v279 pier masonry rhythm')
