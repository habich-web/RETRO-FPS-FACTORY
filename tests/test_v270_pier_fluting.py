from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert s.count('const sector::V fluteCenter=')==2
assert 'if(spring-base>.78)' in s
assert 'if(spring-stationBase>.78)' in s
assert s.count('shaftMid+.025,spring-.51,.17)')==2
print('PASS v270 paired Gothic pier fluting')
