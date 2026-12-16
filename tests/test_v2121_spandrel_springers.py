from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'v2.121: pier-to-arch springer brackets' in s
assert 'if(archHalf>laneStep+laneHalf && archivoltApex>archivoltSpring+.25)' in s
assert 'const sector::V springFace=frameFace+inward*.034' in s
assert 'for(int course=1;course<=3;++course)' in s
assert 'if(inner<outer-.055)' in s
assert 'segment(jambTop,archivoltSpring-.095,archFoot,archivoltSpring+.035,.090)' in s
print('v2.121 spandrel springer source checks PASS')
