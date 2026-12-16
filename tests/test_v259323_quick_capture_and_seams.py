from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
S=(R/'engine/src/sector_demo.cpp').read_text()
class QuickScreenshotAndSeamTests(unittest.TestCase):
 def test_vault_to_vault_seam_closes_lower_wedge(self):
  for key in ('p0','p1','pm'):
   self.assertIn(f':std::min(vaultBoundaryElevation(r,{key}),vaultBoundaryElevation(other,{key}));',S)
 def test_doorway_ownership_unchanged(self):
  self.assertIn('reciprocal&&!r.outdoor&&!other.outdoor',S)
  self.assertIn('const bool mixedRoofOwnership=thisVault!=otherVault;',S)
 def test_menu_and_capture(self):
  menu=(R/'START_HERE.bat').read_text()
  cmd=(R/'tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat').read_text()
  self.assertIn('if errorlevel 12 goto QUICKSHOT',menu)
  self.assertIn('QUICK_CATHEDRAL_SCREENSHOT.bat',menu)
  for arg in ('--seed 18484','--capture-cathedral-room %~2','--capture-yaw-deg %~3','--capture-pitch-deg %~4'):
   self.assertIn(arg,cmd)
  self.assertIn('cathedral_quick_latest.bmp',cmd)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.59.326')
if __name__=='__main__':unittest.main()
