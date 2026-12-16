from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class NativeDecorationClearance(unittest.TestCase):
 def test_native_clearance(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  for token in ('placedArchitecturalDetails','wallClearance=1.25','door.otherRoom','2.25*2.25','footprintRadius+previous.radius+neighborMargin','billboard(c,bottom'):
   self.assertIn(token,s)
 def test_version(self):
  self.assertTrue((ROOT/'VERSION').read_text().strip().startswith('2.59.'))
if __name__=='__main__': unittest.main()
