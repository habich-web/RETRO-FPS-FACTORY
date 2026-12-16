from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
S=(R/'engine/src/renderer.cpp').read_text()
class GableTracery(unittest.TestCase):
 def test_open_gables(self):
  for token in ('v2.403: open gable tracery','for(int flank=-1;flank<=1;flank+=2)','for(int step=0;step<6;++step)','for(int spoke=0;spoke<8;++spoke)'):
   self.assertIn(token,S)
 def test_single_pass(self):self.assertEqual(S.count('v2.403: open gable tracery'),1)
 def test_previous_windows(self):
  self.assertIn('v2.402: recessed paired tracery',S)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.409.0')
