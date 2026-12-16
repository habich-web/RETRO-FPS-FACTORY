from pathlib import Path
S=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
def test_exposed_faces():
 assert 'const bool exposed[4]' in S
 assert 'if(!exposed[face])continue;' in S
def test_outward_extrusion():
 assert 'x-depth1' in S and 'x+1+depth1' in S
 assert 'y-depth1' in S and 'y+1+depth1' in S
def test_visible_structures():
 # v0.9.49 preserves supports, lamps and beams but intentionally resizes them.
 assert 'wallMountedBox(x,y,face,.34,.66,.012,.085,.08,.92)' in S
 assert 'wallMountedBox(x,y,face,.37,.63,.058,.068,.44,.71)' in S
 assert 'architecturalBox(x+.08,.93,y+.43,x+.92,.99,y+.53)' in S
def test_architecture_visual_only():
 assert 'drawArchitecture(w,x,y,combat.profile.palette,shade*sectorLight)' in S
