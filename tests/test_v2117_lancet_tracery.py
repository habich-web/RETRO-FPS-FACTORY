from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'v2.117: backed Gothic lancet tracery' in s
assert 'if(cathedralBayType==1 && panelHigh-panelLow>3.15 && half>.70' in s
assert 'for(int lane=-1;lane<=1;++lane)' in s
assert 'for(int petal=0;petal<4;++petal)' in s
assert 'WallAuditScope wallOwner' in s
print('v2.117 Gothic tracery source checks PASS')
