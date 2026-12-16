from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
class VisibilityOptimization(unittest.TestCase):
 def test_upper_deck_bounded(self):
  b=S[S.index('if(w.upperFloor.present())'):S.index('// v1.57: resolve roof ownership')]
  self.assertIn('for(int uy=upperMinY;uy<upperMaxY',b)
  self.assertIn('upperDx*upperDx+upperDy*upperDy>visibleRadiusSquared',b)
  self.assertNotIn('std::hypot(ux+.5-p.x,uy+.5-p.y)',b)
 def test_portal_fast_rejection(self):
  b=S[S.index('// v2.448: avoid invoking two heavyweight'):S.index('// v0.9.74: close ALL exposed sides')]
  self.assertIn('if(singleCandidate)drawDoorPortal',b)
  self.assertIn('if(wideCandidate)drawWideRoomTransition',b)
 def test_version(self):
  self.assertEqual((Path(__file__).resolve().parents[1]/'VERSION').read_text().strip(),'2.448.0')
