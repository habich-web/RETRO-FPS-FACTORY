from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'if(spring-base>.60)' in s
assert 'if(spring-stationBase>.60)' in s
assert 'spring-.365,spring-.322,.205' in s
assert 'spring-.315,spring-.272,.202' in s
print('PASS layered wall imposts')
