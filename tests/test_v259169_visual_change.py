from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def test_visual_upgrade():
 assert 'glColor3f(.19f*sectorLight,.23f*sectorLight,.32f*sectorLight);' in (ROOT/'engine/src/renderer.cpp').read_text()
 assert int((ROOT/'VERSION').read_text().strip().split('.')[-1]) >= 169
