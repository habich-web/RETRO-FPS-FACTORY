from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
class RoofCrest(unittest.TestCase):
 def test_crest(self):
  s=(R/'engine/src/renderer.cpp').read_text()
  self.assertEqual(s.count('v2.400: roof crest ownership'),1)
  self.assertIn('for(int crest=-3;crest<=3;++crest)',s)
  self.assertIn('for(int tier=0;tier<4;++tier)',s)
  self.assertIn('if(axis==1 && crest==0)continue',s)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.404.0')
