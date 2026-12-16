from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
S=(R/"engine/src/renderer.cpp").read_text()
class PortalAperture(unittest.TestCase):
 def test_closed_spandrel(self):
  b=S[S.index("void portalSpandrel("):S.index("void drawDoorPortal(")]
  self.assertIn("glBegin(GL_TRIANGLES)",b)
  self.assertIn("glBegin(GL_QUADS)",b)
  self.assertIn("if(alongX)",b)
 def test_actual_lintel_ownership(self):
  b=S[S.index("void drawDoorPortal("):S.index("void drawWindowSector(")]
  self.assertIn("const auto solids=architectureSolids(w,x,y)",b)
  self.assertIn("if(b.z0<.85 || b.z0>.90",b)
  self.assertEqual(b.count("portalSpandrel("),2)
  self.assertIn("const bool alongX=sx>.90",b)
  self.assertIn("const bool alongY=sy>.90",b)
 def test_version(self):self.assertEqual((R/"VERSION").read_text().strip(),"2.430.0")
