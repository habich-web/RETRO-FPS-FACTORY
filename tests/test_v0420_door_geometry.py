from pathlib import Path
import unittest
SRC=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class DoorGeometryTests(unittest.TestCase):
 def test_portal_header(self):
  self.assertIn('if(isDoor){',SRC)
  self.assertIn('wallQuad(a,b,apertureTop,apertureTop,r.ceil,r.ceil',SRC)
 def test_opening_limited_to_both_rooms(self):
  self.assertIn('std::min({room.ceil,other.ceil',SRC)
 def test_overlay_clipped(self):
  self.assertIn('z0=std::max(z0,visibleBottom)',SRC)
  self.assertIn('z1=std::min(z1,top)',SRC)
 def test_no_old_moving_panel_artifacts(self):
  self.assertNotIn('point(.93,panelTop-.10)',SRC)
if __name__=='__main__':unittest.main()
