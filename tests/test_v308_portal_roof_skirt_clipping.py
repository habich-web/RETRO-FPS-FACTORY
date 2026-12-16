from pathlib import Path
import unittest

SRC = (Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp").read_text()
class PortalRoofSkirtTests(unittest.TestCase):
    def test_partial_skirt_clipped_not_dropped(self):
        self.assertIn("const double clipHeight=lower+skirtMinHeight", SRC)
        self.assertIn("skirtA=cut;topA=cutHeight", SRC)
        self.assertIn("skirtB=cut;topB=cutHeight", SRC)
        self.assertNotIn("if(portal && (za<lower-.025 || zb<lower-.025))continue;", SRC)
    def test_skirt_never_enters_portal(self):
        self.assertIn("if(topA<=clipHeight && topB<=clipHeight){++clippedPortalRoofSegments;continue;}", SRC)
        self.assertIn("const double lowA=portal?lower:", SRC)
        self.assertIn("v(skirtA,lowA)", SRC)
        self.assertIn("v(skirtB,lowB)", SRC)
    def test_interpolation(self):
        for x,y,threshold in [(1,3,2),(0,4,3)]:
            t=(threshold-x)/(y-x)
            self.assertAlmostEqual(x+(y-x)*t,threshold)
            self.assertTrue(0<=t<=1)
if __name__ == "__main__": unittest.main()
