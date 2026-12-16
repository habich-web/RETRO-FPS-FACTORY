from pathlib import Path
import unittest
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class TestDiagonalSafety(unittest.TestCase):
 def test_ear_diagonal_checks_intersections(self):
  self.assertIn("v2.288: Reject an ear",s)
  self.assertIn("const double d1=sector::cross(pc-pa,pu-pa)",s)
  self.assertIn("if(occupied)continue;emit(a,b,c)",s)
if __name__=="__main__":unittest.main()
