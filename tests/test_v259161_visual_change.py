from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def test_visual_upgrade():
 assert '(.49f*sectorLight+.13f*proximity)' in (ROOT/'engine/src/renderer.cpp').read_text()
 assert int((ROOT/'VERSION').read_text().strip().split('.')[-1]) >= 161
