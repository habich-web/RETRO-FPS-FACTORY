from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
class Test(unittest.TestCase):
 def test_views(self):
  s=(R/'tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat').read_text()
  for x in ['cathedral_quick_latest.bmp 27 0 38','cathedral_room27_reverse.bmp 27 180 38','cathedral_room39_forward.bmp 39 0 38','cathedral_room39_reverse.bmp 39 180 38']:
   self.assertIn(x,s)
 def test_seam(self):
  s=(R/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('wallQuad(p1+nudge,p0+nudge,bottom1,bottom0,high,high,wall.material,art);',s)
  self.assertIn('reciprocal&&!r.outdoor&&!other.outdoor',s)
 def test_version(self): self.assertEqual((R/'VERSION').read_text().strip(),'2.59.326')
if __name__=='__main__':unittest.main()
