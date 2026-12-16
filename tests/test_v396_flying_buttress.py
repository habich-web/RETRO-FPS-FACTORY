from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class FlyingButtress(unittest.TestCase):
 def test_arched_braces(self):
  s=(ROOT/'engine/src/renderer.cpp').read_text()
  self.assertIn('v2.398: single-pass flying buttress composition',s)
  self.assertIn('for(int step=0;step<7;++step)',s)
  self.assertIn('for(int spoke=0;spoke<8;++spoke)',s)
  self.assertIn('const double terminal=fixed+sign*.66',s)
 def test_version(self):self.assertEqual((ROOT/'VERSION').read_text().strip(),'2.404.0')
if __name__=='__main__':unittest.main()
