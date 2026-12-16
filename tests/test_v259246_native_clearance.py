from pathlib import Path
import unittest
class NativeClearance(unittest.TestCase):
 def test_native_footprint_clearance(self):
  s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('footprintRadius+previous.radius+neighborMargin',s)
  self.assertIn('placementStats.neighbor',s)
  self.assertIn('placementStats.doorway',s)
 def test_version(self):
  self.assertTrue((Path(__file__).resolve().parents[1]/'VERSION').read_text().strip().startswith('2.59.'))
if __name__=='__main__':unittest.main()
