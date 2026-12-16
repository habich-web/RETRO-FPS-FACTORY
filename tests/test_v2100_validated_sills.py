import pathlib, unittest
S=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
B=S[S.index('// v2.100: A reciprocal room portal'):S.index('// v2.70 wall ownership ledger:')]
class ValidatedSills(unittest.TestCase):
 def test_only_real_doors_receive_sill(self):
  self.assertIn('const bool hasValidatedCathedralDoor=hasValidPortalNeighbor',B)
  self.assertIn('validDoorWall(door,wallIndex)==resolvedWallNeighbor',B)
  self.assertIn('hasValidatedCathedralDoor && !w.rooms[resolvedWallNeighbor].outdoor',B)
 def test_preserves_color_state(self):
  self.assertIn('glGetFloatv(GL_CURRENT_COLOR,previousColor)',B)
  self.assertIn('glColor4fv(previousColor)',B)
 def test_keeps_slope_and_course_geometry(self):
  self.assertIn('r.floorAt(nearA)',B)
  self.assertIn('blockCount',B)
if __name__=='__main__':unittest.main()
