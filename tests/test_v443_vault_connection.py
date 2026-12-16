from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
S=(R/'engine/src/renderer.cpp').read_text()
class VaultConnection(unittest.TestCase):
 def test_attached_to_wide_transition_only(self):
  b=S[S.index('void drawWideRoomTransition('):S.index('void drawDoorPortal(')]
  self.assertIn('if(!opening.valid)return;',b)
  self.assertIn('v2.443: connect the three-cell transition',b)
  self.assertIn('portalVoussoir(u0,u1,z0,z1,d-.055,d+.055,.024,alongX)',b)
  self.assertIn('middle-.047,.951,depth0-.28',b)
  self.assertIn('depth0-.28,.951,middle-.047',b)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.443.0')
