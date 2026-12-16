from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def test_visual_upgrade():
 assert 'case 2:out.r+=.20f*power;out.g+=.60f*power;out.b+=1.35f*power;break;' in (ROOT/'engine/include/procedural_lighting.hpp').read_text()
 assert int((ROOT/'VERSION').read_text().strip().split('.')[-1]) >= 145
