from pathlib import Path
import unittest
r=Path(__file__).resolve().parents[1]
s=(r/'engine/src/renderer.cpp').read_text()
class ButtressOwnership(unittest.TestCase):
 def test_single_pass(self):
  self.assertEqual(s.count('v2.398: single-pass flying buttress composition'),1)
  self.assertNotIn('v2.396: high-level flying-buttress rhythm',s)
  self.assertNotIn('v2.397: stepped flying-arch bridges',s)
 def test_arch_and_rose_and_pier(self):
  for phrase in ['for(int spoke=0;spoke<8;++spoke)','for(int step=0;step<7;++step)','const double terminal=fixed+sign*.66']:
   self.assertIn(phrase,s)
 def test_version(self):self.assertEqual((r/'VERSION').read_text().strip(),'2.404.0')
