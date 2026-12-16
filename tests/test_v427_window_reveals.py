from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class WindowReveals(unittest.TestCase):
 def test_true_diagonal_reveals(self):
  b=S[S.index('void drawWindowSector('):S.index('bool facesActualDoorPortal(')]
  self.assertIn('v2.427: use directional four-sided reveal strips',b)
  self.assertIn('glBegin(GL_QUADS)',b)
  self.assertIn('vertex(depth,kCrown,y+lateral)',b)
  self.assertIn('vertex(x+lateral,kCrown,depth)',b)
  self.assertNotIn('const double minU=std::min(u0,u1)',b)
 def test_window_only(self):self.assertIn("if(w.rows[y][x]!='W')return;",S)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.427.0')
