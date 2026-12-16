from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class Cohesion(unittest.TestCase):
 def test_cathedral_has_no_second_freestanding_gateway(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('family==2 && room.kind!=72 && room.kind!=73',s)
  self.assertIn('ARCHITECTURE_ROOM_VAULTS:',s)
 def test_wall_banner_is_recessed_and_muted(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('const sector::V cloth=center+inward*.400;',s)
  self.assertIn('glColor3f(.12f,.20f,.27f);',s)
 def test_gallery_is_fresh(self):
  s=(ROOT/'tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat').read_text()
  self.assertIn('del /q "reports\cathedral_visual\cathedral_gallery.bmp"',s)
if __name__=='__main__':unittest.main()
