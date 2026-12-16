import pathlib, unittest
S=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
B=S.split('unsigned sharedVaultJoints=0;',1)[1].split('if(sharedVaultJoints)',1)[0]
class VaultJointClipping(unittest.TestCase):
 def test_crossing_clipped(self):
  self.assertIn('const double t=std::clamp((jointMinHeight-spanA)/slope,0.0,1.0)',B)
  self.assertIn('jointB=cut;',B)
  self.assertIn('jointA=cut;',B)
 def test_no_inverted_joint_submitted(self):
  self.assertIn('if(std::max(spanA,spanB)<=jointMinHeight)continue;',B)
  self.assertIn('if(sector::len2(jointB-jointA)<=1e-12)continue;',B)
 def test_both_faces_use_clipped_endpoints(self):
  self.assertEqual(B.count('v(jointA,jointLowA-.008)'),2)
  self.assertEqual(B.count('v(jointB,jointHighB+.018)'),2)
