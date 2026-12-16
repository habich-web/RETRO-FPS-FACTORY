from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
a=s.index('void drawMonumentalCathedral(')
b=s.index('void drawSuspendedGallery(',a)
part=s[a:b]
assert 'kButtressOffset=3.86' in part
assert 'kBayPitch=2.35' in part
assert 'for(int side=0;side<4;++side)' in part
assert 'architecturalBox(cx+position-.115,.645' in part
assert 'architecturalBox(cx+position-.19,.842' in part
assert 'drawMonumentalCathedral' in part
print('PASS v1.39 perimeter source invariants')
