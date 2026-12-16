from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class WideArch(unittest.TestCase):
 def test_true_pointed_span(self):
  b=S[S.index('void drawWideRoomTransition('):S.index('void drawDoorPortal(')]
  self.assertIn('portalSpandrel(start,middle,.80,.925',b)
  self.assertIn('portalSpandrel(end,middle,.80,.925',b)
  self.assertIn('const double z0=.80+.125*t0',b)
  self.assertNotIn('architecturalTexturedBox(start,.891',b)
  self.assertEqual(b.count('portalVoussoir('),2)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.440.0')
