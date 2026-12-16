import pathlib,unittest
S=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
B=S[S.index('// v2.100: A reciprocal room portal'):S.index('// v2.70 wall ownership ledger:')]
class ThresholdCourses(unittest.TestCase):
 def test_three_courses_and_distinct_stone(self):
  self.assertIn('course<3',B)
  self.assertIn('distances[]={.06*depthScale,.20*depthScale,1.12*depthScale,1.32*depthScale}',B)
  self.assertIn('course==1?art.cathedralFloor:art.cathedralFloorAlt',B)
 def test_sloping_floor(self):
  for x in ('r.floorAt(nearA)','r.floorAt(nearB)','r.floorAt(farA)','r.floorAt(farB)'):self.assertIn(x,B)
 def test_gl_state_restored(self):
  for x in ('GL_TEXTURE_BINDING_2D','glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(oldTexture))','if(!textureEnabled)glDisable(GL_TEXTURE_2D)','if(cullEnabled)glEnable(GL_CULL_FACE)'):self.assertIn(x,B)
 def test_door_guard(self):
  self.assertIn('hasValidPortalNeighbor',B)
  self.assertIn('isGothicMasonryKind(w.rooms[resolvedWallNeighbor].kind)',B)
if __name__=='__main__':unittest.main()
