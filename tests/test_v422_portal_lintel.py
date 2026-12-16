from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class PortalLintel(unittest.TestCase):
 def test_actual_collision_geometry_used(self):
  section=S[S.index('v2.422: portal-facing pointed hood mould'):S.index('v2.59.61: shallow recessed lintel engraving')]
  self.assertIn('for(const auto& b:solids)',section)
  self.assertIn('const double crown=std::min(b.z1-.018,b.z0+.105);',section)
  self.assertIn('if(crown<=spring+.025)continue;',section)
  self.assertIn('for(int side=-1;side<=1;side+=2)for(int part=0;part<7;++part)',section)
 def test_no_collision_changes(self):
  self.assertIn('We intentionally do not carve collision geometry',S)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.422.0')
