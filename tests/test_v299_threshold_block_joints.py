import pathlib,unittest
S=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
B=S[S.index('// v2.100: A reciprocal room portal'):S.index('// v2.70 wall ownership ledger:')]
class ThresholdBlockJoints(unittest.TestCase):
 def test_bounded_joints(self):
  self.assertIn('std::clamp(static_cast<int>(std::ceil(spanLength/1.15)),1,12)',B)
  self.assertIn('joint<blockCount',B)
 def test_only_middle_course(self):
  self.assertIn('left+inward*distances[1]',B)
  self.assertIn('right+inward*distances[2]',B)
 def test_sloping_surface(self):
  for name in ('a0','b0','a1','b1'):self.assertIn('r.floorAt('+name+')',B)
 def test_guard_and_restore(self):
  self.assertIn('hasValidPortalNeighbor',B)
  self.assertIn('glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(oldTexture))',B)
  self.assertIn('if(cullEnabled)glEnable(GL_CULL_FACE)',B)
if __name__=='__main__':unittest.main()
