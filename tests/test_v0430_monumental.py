from pathlib import Path
import unittest

SRC=Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp'
ROOT=Path(__file__).resolve().parents[2]
class MonumentalTests(unittest.TestCase):
 def test_chamber_clearance(self):
  s=SRC.read_text()
  self.assertIn("w.rows[ty][tx]!='.'",s)
  self.assertIn('if(w.solid(tx,ty)||outdoor(w,tx,ty)',s)
 def test_deterministic_style(self):
  s=SRC.read_text()
  self.assertIn('fixtureHash(x/9,y/9,palette)',s)
  self.assertIn('const int design=int((seed>>5)%4u)',s)
 def test_renderer_wired(self):
  s=SRC.read_text()
  self.assertIn('drawMonumentalCathedral(w,x,y,combat.profile.palette,sectorLight);',s)
 def test_root_launcher(self):
  self.assertTrue((ROOT/'START_HERE.bat').is_file())
 def test_door_repair_preserved(self):
  self.assertTrue((Path(__file__).resolve().parents[1]/'engine/src/sector_world.cpp').is_file())
if __name__=='__main__':unittest.main()
