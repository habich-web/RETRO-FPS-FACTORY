from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def test_visual_upgrade():
 assert 'out.r+=1.42f*power;out.g+=.57f*power;out.b+=.20f*power;' in (ROOT/'engine/include/procedural_lighting.hpp').read_text()
 assert int((ROOT/'VERSION').read_text().strip().split('.')[-1]) >= 146
