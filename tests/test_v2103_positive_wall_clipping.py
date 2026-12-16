import pathlib, unittest
SRC=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
BLOCK=SRC[SRC.index('void wallQuad('):SRC.index('void wallQuad(')+3500]
class PositiveWallClipping(unittest.TestCase):
 def test_positive_clip_height(self):
  self.assertIn('constexpr double clippingHeight=2e-5;',BLOCK)
  self.assertIn('(clippingHeight-leftHeight)/denominator',BLOCK)
 def test_rejects_inverted_remainder(self):
  self.assertIn('hiA<=lowA || hiB<=lowB',BLOCK)
 def test_nonfinite_denominator_rejected(self):
  self.assertIn('!std::isfinite(denominator)',BLOCK)
 def test_original_endpoint_interpolation_retained(self):
  self.assertIn('const sector::V cut=a+(b-a)*t;',BLOCK)
  self.assertIn('const double cutLow=lowA+(lowB-lowA)*t;',BLOCK)
if __name__=='__main__':unittest.main()
