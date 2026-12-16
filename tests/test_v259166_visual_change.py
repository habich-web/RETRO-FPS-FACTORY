from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def test_visual_upgrade():
 assert 'glColor3f(.18f*sectorLight*roofUnderlayShade,.22f*sectorLight*roofUnderlayShade,.29f*sectorLight*roofUnderlayShade);' in (ROOT/'engine/src/renderer.cpp').read_text()
 assert int((ROOT/'VERSION').read_text().strip().split('.')[-1]) >= 166
