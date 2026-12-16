from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class Clerestory(unittest.TestCase):
 def test_geometry(self):
  s=(ROOT/'engine/src/renderer.cpp').read_text()
  self.assertIn('v2.395: Three-layer clerestory tracery',s)
  self.assertIn('for(int side=0;side<4;++side)',s)
  self.assertIn('for(int bay=-1;bay<=1;++bay)',s)
  self.assertIn('for(int tier=0;tier<3;++tier)',s)
 def test_version(self): self.assertEqual((ROOT/'VERSION').read_text().strip(),'2.404.0')
if __name__=='__main__':unittest.main()
