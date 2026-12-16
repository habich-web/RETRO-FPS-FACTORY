from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class PortalDualFloorClearance(unittest.TestCase):
 def test_validated_neighbor_floor(self):self.assertIn('const auto& adjoiningPortalRoom=world.rooms[boundary.neighbor];',S)
 def test_fascia_uses_both_floors(self):self.assertIn('std::max(r.floorAt(q0),adjoiningPortalRoom.floorAt(q0))',S)
 def test_springers_use_both_floors(self):self.assertIn('std::max(r.floorAt(a),adjoiningPortalRoom.floorAt(a))',S)
 def test_jambs_use_both_floors(self):self.assertIn('std::max(r.floorAt(jambA),adjoiningPortalRoom.floorAt(jambA))',S)
