from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def test_single_vault_structure():
 s=(ROOT/'engine/src/sector_demo.cpp').read_text()
 assert 'v2.59.208: remove the six overlapping 206 transverse strips' in s
 assert 'const double halfWidth=.20,depth=.19;' in s
 assert 'const double halfWidth=.17,depth=.19;' in s
 assert 'const double radius=.48;' in s
 assert 'const double offset=station*.54;' not in s
 assert 'Four large crossing bosses anchor' not in s
def test_capture_and_portals_preserved():
 s=(ROOT/'engine/src/sector_demo.cpp').read_text()
 assert '--capture-pitch-deg' in s
 assert 'if(wall.neighbor>=0 || isDoorWall(index,wi,doors))continue;' in s
 assert 'RETRO FPS FACTORY 2.59.210' in s
