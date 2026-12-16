from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class AuditReliability(unittest.TestCase):
 def test_newline_not_literal_slash_n(self):
  self.assertIn('upper_wall_patches=%u\\n"',S)
  self.assertNotIn('thin_joint_segments=%u\\\\n"',S)
 def test_log_for_joint_only_rooms(self):
  self.assertIn('vaultUnpaired || sharedVaultJoints)',S)
 def test_differing_roof_edge_counter(self):
  self.assertIn('++vaultDifferingRoofEdges;',S)
 def test_thin_joint_counter(self):
  self.assertIn('++vaultThinJointSegments;continue;',S)
 def test_no_geometry_changed(self):
  self.assertIn('constexpr double seamDepth=.065;',S)
