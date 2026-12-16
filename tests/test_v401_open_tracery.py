from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
S=(R/'engine/src/renderer.cpp').read_text()
class OpenTracery(unittest.TestCase):
 def test_architecture(self):
  for fragment in ('v2.401: paired open tracery screens','for(int lancet=-1;lancet<=1;lancet+=2)','for(int post=-1;post<=1;post+=2)','for(int step=0;step<5;++step)'):
   self.assertIn(fragment,S)
 def test_single_owner(self):self.assertEqual(S.count('v2.401: paired open tracery screens'),1)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.409.0')
