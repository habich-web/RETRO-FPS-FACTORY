from pathlib import Path
import unittest

SOURCE=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class HeightClearance(unittest.TestCase):
 def test_vertical_separation(self):
  self.assertIn('top<=previous.bottom || bottom>=previous.top',SOURCE)
 def test_variable_width(self):
  self.assertIn('footprintRadius+previous.radius+neighborMargin',SOURCE)
 def test_bounds_recorded(self):
  self.assertIn('placedArchitecturalDetails.push_back({c,footprintRadius,bottom,top,family})',SOURCE)
 def test_door_protection_retained(self):
  self.assertIn('++placementStats.doorway',SOURCE)
if __name__=='__main__': unittest.main()
