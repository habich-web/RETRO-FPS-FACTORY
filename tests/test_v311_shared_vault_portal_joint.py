from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class SharedVaultPortalJoint(unittest.TestCase):
 def test_portal_overlap_clipped_to_lintel(self):
  self.assertIn('jointIsPortal?std::max(boundary.lintel,jointLowA)',S)
  self.assertIn('jointIsPortal?std::max(boundary.lintel,jointLowB)',S)
 def test_both_faces_use_clipped_bottom(self):
  self.assertEqual(S.count('v(jointA,jointBottomA)'),2)
  self.assertEqual(S.count('v(jointB,jointBottomB)'),2)
 def test_reject_collapsed_joint(self):
  self.assertIn('jointBottomA>=jointHighA+.018 || jointBottomB>=jointHighB+.018',S)
if __name__=='__main__':unittest.main()
