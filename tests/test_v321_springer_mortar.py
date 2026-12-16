from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class SpringerMasonry(unittest.TestCase):
 def test_real_mortar_gaps(self):
  self.assertIn("const double sampleA=d0+insetA;",S)
  self.assertIn("const double sampleB=d1-insetB;",S)
  self.assertIn("if(sampleB<=sampleA)continue;",S)
 def test_profile_and_floor_use_inset_positions(self):
  self.assertIn("const double roofA=zAt(a),roofB=zAt(b);",S)
  self.assertIn("const double floorA=std::max(r.floorAt(a),adjoiningPortalRoom.floorAt(a));",S)
 def test_taper_uses_actual_endpoints(self):
  self.assertIn("1.0-sampleA/bracketSpan",S)
  self.assertIn("1.0-sampleB/bracketSpan",S)
 def test_door_clearance(self):
  self.assertIn("roofA-depthA<floorA+2.35 || roofB-depthB<floorB+2.35",S)
 def test_ms_compile_fix(self):
  self.assertNotIn("sector::len(",S)
