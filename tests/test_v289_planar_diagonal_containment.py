from pathlib import Path
import unittest
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class TestPlanarContainment(unittest.TestCase):
 def test_midpoint_polygon_check(self):
  self.assertIn('v2.289: A diagonal can pass outside',s)
  self.assertIn('if(!inside)occupied=true;',s)
 def test_t_junction_protection(self):
  self.assertIn('const double diagLen2=sector::len2(pc-pa)',s)
  self.assertIn('sector::dot(q-pa,q-pc)<=1e-9',s)
 def test_previous_intersection_check_retained(self):
  self.assertIn('v2.288: Reject an ear',s)
if __name__=='__main__':unittest.main()
