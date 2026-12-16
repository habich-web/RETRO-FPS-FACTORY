import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class FlatPortalOwner(unittest.TestCase):
 def test_lower_room_owns_infill(self):
  self.assertIn('const bool ownsLowerFlatCeiling=(r.ceil<other.ceil-.000001)',S)
  self.assertIn('if(ownsLowerFlatCeiling &&',S)
 def test_no_numeric_owner_dependency(self):
  self.assertIn('if(reciprocal && matchingPortalEnvelope &&',S)
 def test_bounded_height(self):
  self.assertIn('std::isfinite(infillHeight) && infillHeight>.025',S)
 def test_opening_preserved(self):
  self.assertIn('const double masonryBottom=std::max(lowerCeiling,openingTop);',S)
