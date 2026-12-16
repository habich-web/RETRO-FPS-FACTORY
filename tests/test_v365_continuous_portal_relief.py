from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class PortalRelief(unittest.TestCase):
 def test_one_continuous_vertical_surface(self):
  self.assertIn('const int capCourses=1;',S)
  self.assertIn('wallQuad(a,b,courseBottom,courseBottom,courseTop,courseTop,capMaterial,art)',S)
 def test_reverse_face_retained(self):
  self.assertIn('wallQuad(b+offset,a+offset,courseBottom,courseBottom,',S)
 def test_bays_retained(self):
  self.assertIn('const int capBays=std::clamp(int(std::ceil(edgeLen/2.0)),1,32)',S)
 def test_internal_relief_tessellation(self):
  self.assertIn('const int reliefRows=basalt && height>.1?',S)
