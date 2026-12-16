from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class GeometryRegression(unittest.TestCase):
 def test_change(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('size_t(wall.neighbor)>=w.rooms.size()',s,'invalid portal must not dereference')
if __name__=="__main__":unittest.main()
