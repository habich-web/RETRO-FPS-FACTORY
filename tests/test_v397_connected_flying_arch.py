from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
class ConnectedFlyingArch(unittest.TestCase):
 def test_arch_and_support(self):
  s=(R/'engine/src/renderer.cpp').read_text()
  self.assertIn('v2.398: single-pass flying buttress composition',s)
  self.assertIn('for(int step=0;step<7;++step)',s)
  self.assertIn('const double terminal=fixed+sign*.66',s)
 def test_version(self):
  self.assertEqual((R/'VERSION').read_text().strip(),'2.404.0')
if __name__=='__main__':unittest.main()
