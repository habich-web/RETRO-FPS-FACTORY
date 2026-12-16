from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def test_visual_upgrade():
 assert 'RGB out{.61f,.64f,.72f};' in (ROOT/'engine/include/procedural_lighting.hpp').read_text()
 assert int((ROOT/'VERSION').read_text().strip().split('.')[-1]) >= 149
