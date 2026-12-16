from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
a=s.index('void drawMonumentalCathedral(');b=s.index('\nvoid ',a+10);r=s[a:b]
assert 'v1.65: shared clerestory wash' in r
assert 'for(int wash=0;wash<2;++wash)' in r
assert 'windowLitStone((wash==0?.49f:.34f)*brightness,amber,falloff)' in r
assert 'for(int pane=-1;pane<=1;++pane)' in r
assert 'inward*(.065+.025*wash)' in r
print('PASS: shared warm/cool clerestory wash and distance falloff present')
