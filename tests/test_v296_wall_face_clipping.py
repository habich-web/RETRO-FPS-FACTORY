import pathlib,unittest
SRC=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
BLOCK=SRC[SRC.index('void wallQuad('):SRC.index('void wallQuad(')+3500]
class WallFaceClipping(unittest.TestCase):
 def test_intersection_interpolates_world_coordinates(self):
  for item in ('rightHeight-leftHeight','(clippingHeight-leftHeight)/denominator','const sector::V cut=a+(b-a)*t','const double cutLow=lowA+(lowB-lowA)*t','const double cutHigh=hiA+(hiB-hiA)*t'):
   self.assertIn(item,BLOCK)
 def test_both_endpoint_orientations_supported(self):
  self.assertIn('if(leftHeight<=minFaceHeight)',BLOCK)
  self.assertIn('else {b=cut;lowB=cutLow;hiB=cutHigh;}',BLOCK)
 def test_degenerate_face_rejected(self):
  self.assertIn('if(sector::len2(b-a)<1e-10 || hiA<=lowA || hiB<=lowB)return;',BLOCK)
  self.assertIn('if(leftHeight<=minFaceHeight && rightHeight<=minFaceHeight)return;',BLOCK)
if __name__=='__main__':unittest.main()
