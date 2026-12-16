from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class WideStructure(unittest.TestCase):
 def test_shoulder_piers_and_springers(self):
  b=S[S.index('void drawWideRoomTransition('):S.index('void drawDoorPortal(')]
  self.assertIn('v2.441: shoulder-to-arch structural composition',b)
  self.assertIn('for(int section=0;section<3;++section)',b)
  self.assertIn('const double u=side==0?start-.30:end+.30',b)
  self.assertIn('Longitudinal springer courses',b)
  self.assertIn('if(!opening.valid)return',b)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.441.0')
