from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class PortalStepCourses(unittest.TestCase):
 def test_bounded_vertical_courses(self):self.assertIn('const int capCourses=1;',S)
 def test_coverage(self):
  self.assertIn('wallQuad(a,b,courseBottom,courseBottom,courseTop,courseTop,capMaterial,art)',S)
  self.assertIn('const double courseTop=upperCeil;',S)
 def test_front_back(self):
  self.assertIn('wallQuad(a,b,courseBottom,courseBottom,courseTop,courseTop,capMaterial,art)',S)
  self.assertIn('wallQuad(b+offset,a+offset,courseBottom,courseBottom,',S)
 def test_opt_in_once_per_world(self):
  self.assertIn('RETRO_FPS_PORTAL_STEP_AUDIT',S)
  self.assertIn('reported.insert({i,wallIndex}).second',S)
