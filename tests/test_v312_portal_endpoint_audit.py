from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class PortalEndpointAudit(unittest.TestCase):
 def test_both_ends_sampled(self):
  self.assertIn('room.floorAt(wall.a)',S)
  self.assertIn('room.floorAt(wall.b)',S)
 def test_minimum_clearance_drives_closed_flag(self):
  self.assertIn('minimumClearance<=.01',S)
  self.assertIn('std::min(clearanceStart,clearanceEnd)',S)
 def test_csv_includes_both_clearances(self):
  self.assertIn('lower_clearance_start,lower_clearance_end,header_height',S)
 def test_slope_flag(self):
  self.assertIn('UNEVEN_PORTAL_CLEARANCE',S)
if __name__=='__main__':unittest.main()
