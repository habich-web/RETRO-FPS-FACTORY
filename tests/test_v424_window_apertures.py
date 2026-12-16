from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
S=(R/'engine/src/renderer.cpp').read_text()
class WindowApertures(unittest.TestCase):
 def test_actual_window_sector_modified(self):
  start=S.index('void drawWindowSector(')
  end=S.index('void wallMountedBox(',start)
  block=S[start:end]
  self.assertIn('v2.424: reshape actual window-sector upper corners',block)
  self.assertIn('for(int course=0;course<12;++course)',block)
  self.assertIn('if(horizontal)',block)
  self.assertIn('architecturalTexturedBox(x+std::min(outer,inner),lo,y+.417,',block)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.424.0')
