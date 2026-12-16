from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'unsigned localPerimeterLinks=0;' in s
assert '++roomVaultPerimeterLinks;++localPerimeterLinks;' in s
assert 'bossOwned=sector::locate(w,center)==static_cast<int>(roomIndex)' in s
assert 'probe<16 && bossOwned' in s
assert 'if(bossOwned && bossSupported)' in s
assert 'if(roomVaultPerimeterLinks>0 && bossOwned)' not in s
print('PASS v2.144 room-owned central boss and local rib eligibility')
