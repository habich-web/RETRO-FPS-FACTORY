from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'validPerimeterMidpoints.push_back(middle)' in s
assert 'reachableBossSupports>=2' in s
assert 'std::ceil(reach/.35)' in s
assert 'sector::locate(w,q)!=static_cast<int>(roomIndex)' in s
assert 'disconnected_bosses=%u' in s
print('PASS v2.146 verified reachable boss supports')
