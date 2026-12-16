from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class WideReturnMasonry(unittest.TestCase):
 def test_face_connection_and_orientation(self):
  b=S[S.index('void drawWideRoomTransition('):S.index('void drawDoorPortal(')]
  self.assertIn('v2.442: return-wall masonry',b)
  self.assertIn('for(int course=0;course<5;++course)',b)
  self.assertIn('depth0-.14',b)
  self.assertIn('depth1+.14',b)
  self.assertIn('u=side==0?start-.31:end+.31',b)
  self.assertIn('if(alongX)',b)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.442.0')
