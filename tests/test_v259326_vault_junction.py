from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class VaultJunction(unittest.TestCase):
 def test_bidirectional_profile_masonry(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('the opposite winding too',s)
  self.assertIn('v(a,highA+.018)',s)
  self.assertIn('v(a,lowA-.008)',s)
 def test_reduced_cathedral_assembly_height(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('cathedralBay?2.15:3.65',s)
  self.assertIn('room.kind!=72 && room.kind!=73',s)
 def test_extra_capture_views(self):
  s=(ROOT/'tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat').read_text()
  self.assertIn('cathedral_room27_junction_close.bmp',s)
  self.assertIn('cathedral_room39_junction_close.bmp',s)
if __name__=='__main__':unittest.main()
