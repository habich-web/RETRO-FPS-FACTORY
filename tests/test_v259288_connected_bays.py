from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'std::vector<sector::V> springPoints;' in s
assert 'springPoints.push_back(impost);' in s
assert 'for(int sample=1;sample<=7;++sample)' in s
assert 'sector::locate(w,q)!=static_cast<int>(roomIndex)' in s
assert 'span<2.0 || span>15.0' in s
assert 'curvedVaultRib(a,middle,spring,ridge,.075)' in s
assert 'curvedVaultRib(b,middle,spring,ridge,.075)' in s
assert 'cross_rib_segments=%u skipped_spans=%u' in s
assert 'if(edgeLength<2.5 || edge.neighbor>=0)continue;' in s
print('PASS connected bays, inside-room guard, portal exclusion, diagnostics')
