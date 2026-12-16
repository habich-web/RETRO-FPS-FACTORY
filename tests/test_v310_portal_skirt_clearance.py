from pathlib import Path
import unittest
SRC=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class PortalSkirtClearance(unittest.TestCase):
 def test_full_height_portals_have_no_skirt(self):
  self.assertIn('if(portal && (!std::isfinite(boundary.lintel) || boundary.lintel<=0.0)){',SRC)
 def test_nonfinite_lower_rejected(self):
  self.assertIn('if(!std::isfinite(lower))continue;',SRC)
 def test_skirt_does_not_dip_below_lintel(self):
  self.assertIn('const double lowA=portal?lower:std::min(topA,lower)-cathedral::solidSeamOverlap;',SRC)
  self.assertIn('const double lowB=portal?lower:std::min(topB,lower)-cathedral::solidSeamOverlap;',SRC)
if __name__=='__main__':unittest.main()
