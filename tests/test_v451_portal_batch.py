from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class PortalBatch(unittest.TestCase):
 def test_single_batch_for_portal_solids(self):
  b=S[S.index('void drawDoorPortal('):S.index('// v2.430: real pointed silhouettes')]
  self.assertIn('glBegin(GL_QUADS);',b)
  self.assertIn('for(const auto& b:solids)emitArchitecturalTexturedBox',b)
  self.assertIn('glEnd();',b)
  self.assertNotIn('for(const auto& b:solids)architecturalTexturedBox',b)
 def test_legacy_geometry_emission_preserved(self):
  b=S[S.index('void emitArchitecturalTexturedBox('):S.index('// v0.9.79: partial-height')]
  self.assertEqual(b.count(' q('),6)
  self.assertIn('emitArchitecturalTexturedBox(x0,y0,z0,x1,y1,z1)',b)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.451.0')
