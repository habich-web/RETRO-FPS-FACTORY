from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'v2.120: three-dimensional blind-arcade archivolt' in s
assert 'if(cathedralBayType==1 && panelHigh-panelLow>3.15 && half>.70' in s
assert 'const double archHalf=frameHalf-.075' in s
assert 'if(archHalf>laneStep+laneHalf && archivoltApex>archivoltSpring+.25)' in s
assert 'for(int order=0;order<2;++order)' in s
assert 'for(int joint=1;joint<=5;++joint)' in s
assert 'const sector::V archFace=frameFace+inward*.026' in s
print('v2.120 archivolt source checks PASS')
