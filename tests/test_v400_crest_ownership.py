from pathlib import Path
import unittest
r=Path(__file__).resolve().parents[1]
s=(r/'engine/src/renderer.cpp').read_text()
class CrestOwnership(unittest.TestCase):
 def test_crossing_once(self):
  self.assertIn('if(axis==1 && crest==0)continue',s)
  self.assertIn('const double taper=1.0-.10*std::abs(crest)',s)
 def test_no_corner_duplicates(self):
  self.assertNotIn('Four corner crest clusters emphasize',s)
  self.assertIn('v1.52: chamber-scale corner pinnacles',s)
 def test_gable_shoulders(self):
  self.assertIn('Graduated gable shoulders frame the roof crossing',s)
 def test_version(self):self.assertEqual((r/'VERSION').read_text().strip(),'2.409.0')
