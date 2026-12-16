from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const double lintelBottom=std::max(floor+.01,apertureTop-.11)' not in s
assert 'const double sharedRoof=std::min(r.ceil,neighbor.ceil);' in s
assert 'wallQuad(wall.a,wall.b,apertureTop,apertureTop,corniceTop,corniceTop,6,art)' in s
assert 'wallQuad(wall.a,leftInner,leftOuterFloor,leftInnerFloor,apertureTop,apertureTop,vaultedDoor?6:1,art)' in s
assert 'wallQuad(rightInner,wall.b,rightInnerFloor,rightOuterFloor,apertureTop,apertureTop,vaultedDoor?6:1,art)' in s
assert 'apertureTop<std::min(r.ceil,neighbor.ceil)-.025' in s
print('PASS: doorway aperture remains free of frame lintel; Gothic jambs match basalt')
