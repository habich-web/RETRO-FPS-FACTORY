import pathlib,unittest
S=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
B=S.split('unsigned sharedVaultJoints=0;',1)[1].split('if(sharedVaultJoints)',1)[0]
class CurvedVaultJoint(unittest.TestCase):
 def test_midpoint_profile(self):
  self.assertIn('roofLevels(midpoint)',B)
  self.assertIn('std::abs(highMid-(highA+highB)*.5)>.012',B)
 def test_adaptive_split(self):
  self.assertIn('const int patches=curved?2:1;',B)
  self.assertIn('for(int patch=0;patch<patches;++patch)',B)
 def test_clip_per_patch(self):
  self.assertIn('const double spanA=topStart-bottomStart,spanB=topFinish-bottomFinish;',B)
  self.assertIn('if(std::max(spanA,spanB)<=jointMinHeight)continue;',B)
 def test_two_sided(self):
  self.assertEqual(B.count('auditedBegin(GL_QUADS);'),2)
