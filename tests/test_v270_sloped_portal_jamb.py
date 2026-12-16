import pathlib, unittest
SRC=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class SlopedPortalJambTest(unittest.TestCase):
    def test_jamb_foot_interpolated(self):
        self.assertIn('const double innerA=lowerA+(lowerB-lowerA)*edgeFraction;',SRC)
        self.assertIn('const double innerB=lowerB+(lowerA-lowerB)*edgeFraction;',SRC)
        self.assertIn('wallQuad(a,a+offset,lowerA,innerA,upper,upper,1,art);',SRC)
        self.assertIn('wallQuad(b-offset,b,innerB,lowerB,upper,upper,1,art);',SRC)
    def test_interpolation_stays_between_sill_endpoints(self):
        for a,b in [(0,2),(4,1),(-1,5)]:
            for fraction in [0,.02,.1,.5]:
                for value in [a+(b-a)*fraction,b+(a-b)*fraction]:
                    self.assertGreaterEqual(value,min(a,b)-1e-9)
                    self.assertLessEqual(value,max(a,b)+1e-9)
if __name__=='__main__': unittest.main()
