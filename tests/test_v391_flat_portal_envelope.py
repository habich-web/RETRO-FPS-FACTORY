import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class FlatEnvelopeRegression(unittest.TestCase):
 def test_validates_both_room_heights(self):
  self.assertIn("r.ceil>r.floor+.05", S)
  self.assertIn("other.ceil>other.floor+.05", S)
 def test_validates_finite_floor_and_ceiling(self):
  for x in ("std::isfinite(r.ceil)","std::isfinite(other.ceil)","std::isfinite(r.floor)","std::isfinite(other.floor)"):
   self.assertIn(x,S)
 def test_validates_opening_height(self):
  self.assertIn("openingTop>=std::max(r.floor,other.floor)-.04",S)
 def test_guards_mesh_submission(self):
  self.assertIn("if(validFlatEnvelope && ownsLowerFlatCeiling &&",S)
if __name__=="__main__": unittest.main()
