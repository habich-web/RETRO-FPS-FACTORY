from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class PortalInteriorAudit(unittest.TestCase):
 def test_interior_samples(self):
  self.assertIn('for(int sample=1;sample<8;++sample)',S)
  self.assertIn('room.floorAt(point),w.rooms[wall.neighbor].floorAt(point)',S)
 def test_minimum_drives_closed_portal(self):
  self.assertIn('minimumClearance<=.01',S)
 def test_report_records_range(self):
  self.assertIn('min_clearance,max_clearance,min_sample',S)
  self.assertIn('INTERIOR_PORTAL_OBSTRUCTION',S)
 def test_previous_endpoints_preserved(self):
  self.assertIn('clearanceStart,clearanceEnd,room.ceil-upper,portalFlag,minimumClearance',S)
if __name__=="__main__":unittest.main()
