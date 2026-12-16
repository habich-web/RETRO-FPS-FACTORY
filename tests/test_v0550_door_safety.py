from pathlib import Path
import unittest
s= (Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class DoorSafety(unittest.TestCase):
 def test_no_closed_neighbor_index(self):
  self.assertNotIn('const auto& neighbor=w.rooms[wall.neighbor]',s)
  self.assertIn('w.rooms[otherIndex]',s)
 def test_reciprocal_lookup(self):
  self.assertIn('portalDoor->otherRoom:portalDoor->room',s)
 def test_no_duplicate_frame(self):
  self.assertIn('(int)i==portalDoor->room && span>',s)
 def test_depth_separation(self):
  self.assertIn('low+.12,.08',s)
  self.assertIn('z,.16',s)
 def test_two_sided(self):
  self.assertIn('wasCulling=glIsEnabled(GL_CULL_FACE)',s)
if __name__=='__main__':unittest.main()
