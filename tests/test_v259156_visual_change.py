from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def test_visual_upgrade():
 assert 'const float localGlow=0.16f*std::exp(-float(distance)*.20f);' in (ROOT/'engine/src/renderer.cpp').read_text()
 assert int((ROOT/'VERSION').read_text().strip().split('.')[-1]) >= 156
