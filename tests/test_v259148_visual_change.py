from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def test_visual_upgrade():
 assert 'out.r+=.27f*power;out.g+=.55f*power;out.b+=1.32f*power;' in (ROOT/'engine/include/procedural_lighting.hpp').read_text()
 assert int((ROOT/'VERSION').read_text().strip().split('.')[-1]) >= 148
