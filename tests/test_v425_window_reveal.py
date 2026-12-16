from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
B=S[S.index('void drawWindowSector('):S.index('bool facesActualDoorPortal(',S.index('void drawWindowSector('))]
class WindowReveal(unittest.TestCase):
 def test_reveal_anchored_to_actual_aperture(self):
  self.assertIn('constexpr int kArchCourses=24;',B)
  self.assertIn('constexpr double kSpring=.565, kCrown=.79;',B)
  self.assertIn('constexpr double kLeft=.15, kRight=.85, kCenter=.5;',B)
  self.assertIn('const double inner1=edge+(kCenter-edge)*t1;',B)
 def test_both_faces_both_orientations(self):
  for token in ('x+.402,lo,y+lip0','x+.578,lo,y+lip0','x+lip0,lo,y+.402','x+lip0,lo,y+.578'):
   self.assertIn(token,B)
 def test_open_center_and_sill(self):
  self.assertIn('without crossing the central aperture',B)
  self.assertIn('architecturalTexturedBox(x+.399,.315,y+.145',B)
  self.assertNotIn('for(int course=0;course<12;++course)',B)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.425.0')
