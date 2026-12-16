from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class PortalElevation(unittest.TestCase):
 def test_actual_solids_own_elevation(self):
  section=S[S.index('v2.423: portal-owned Gothic elevation'):S.index('v2.59.61: shallow recessed lintel engraving')]
  self.assertIn('for(const auto& b:solids)',section)
  self.assertIn('const double crown=std::min(b.z1-.025,b.z0+.135);',section)
  self.assertIn('for(int part=0;part<18;++part)',section)
  self.assertIn('v2.423: engaged portal jamb courses',section)
  self.assertNotIn('for(int part=0;part<7;++part)',section)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.423.0')
