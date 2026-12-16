from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
S=(ROOT/'engine/src/renderer.cpp').read_text()
class VisiblePortal(unittest.TestCase):
 def test_surface_lights(self):
  p=S.split('void drawDoorPortal(',1)[1].split('void drawWindowSector(',1)[0]
  for token in ('b.y0-.003','b.y1+.003','b.x0-.003','b.x1+.003','glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(previousTexture))'):
   self.assertIn(token,p)
 def test_version(self):self.assertEqual((ROOT/'VERSION.txt').read_text().strip(),'0.54.0')
