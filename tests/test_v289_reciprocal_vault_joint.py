import pathlib, unittest
S=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
B=S.split('unsigned sharedVaultJoints=0;',1)[1].split('if(sharedVaultJoints)',1)[0]
class VaultJoint(unittest.TestCase):
 def test_reciprocal_edge_required(self):
  self.assertIn('if(opposite.neighbor!=static_cast<int>(index))continue;',B)
  self.assertIn('if(!reciprocal)continue;',B)
 def test_reversed_edges_supported(self):
  self.assertIn('endpointsClose(boundary.a,opposite.b)&&endpointsClose(boundary.b,opposite.a)',B)
 def test_adaptive_joint_density(self):
  self.assertIn('const int jointSteps=std::clamp',B)
 def test_nonfinite_heights_rejected(self):
  self.assertIn('!std::isfinite(highA)||!std::isfinite(highB)',B)
