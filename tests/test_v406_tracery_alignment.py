from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
S=(R/"engine/src/renderer.cpp").read_text()
class TraceryAlignment(unittest.TestCase):
 def test_two_identical_spacings(self):
  self.assertEqual(S.count('const double lancetSpread=.158+.011*((design+side+bay+12)%4);'),2)
  self.assertEqual(S.count('const double along=center+lancet*lancetSpread;'),2)
  self.assertNotIn('const double along=center+lancet*.175;',S)
 def test_rose_variation(self):
  self.assertIn('const double roseRadius=.071+.005*((design+side+bay+12)%4);',S)
  self.assertIn('std::cos(angle)*roseRadius',S)
 def test_version(self):self.assertEqual((R/"VERSION").read_text().strip(),"2.409.0")
