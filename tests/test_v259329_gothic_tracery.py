from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class GothicTracery329(unittest.TestCase):
 def test_narrow_pointed_glass_and_masonry(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('v2.59.329: replace the wide neon panel',s)
  self.assertIn('const double glassHalf=std::min(.24,half*.20);',s)
  self.assertIn('const sector::V stoneFace=center+inward*.38;',s)
  self.assertIn('Narrow jambs and a stone apex',s)
  self.assertNotIn('outer-along*.56,glowLow-.48',s)
 def test_critical_build_files(self):
  for name in ['START_HERE.bat','tools/build_msvc_cmd.bat','generator/build_game.py','tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat','tools/cathedral_quick_gallery.py']:
   self.assertTrue((ROOT/name).is_file(),name)
 def test_release_version(self):
  self.assertEqual((ROOT/'VERSION').read_text().strip(),'2.59.329')
if __name__=='__main__':unittest.main()
