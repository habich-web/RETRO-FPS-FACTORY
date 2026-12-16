from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def test_visual_upgrade():
 assert 'out.r+=.21f*power;out.g+=.66f*power;out.b+=1.46f*power;' in (ROOT/'engine/include/procedural_lighting.hpp').read_text()
 assert int((ROOT/'VERSION').read_text().strip().split('.')[-1]) >= 147
