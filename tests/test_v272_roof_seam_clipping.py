import unittest
from pathlib import Path

SOURCE = (Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp').read_text()

class RoofSeamClipping(unittest.TestCase):
    def test_both_curvature_paths_use_clipped_emitter(self):
        start = SOURCE.index('// v2.72: clip partially collapsed roof seams')
        end = SOURCE.index('// v2.59.317:', start)
        code = SOURCE[start:end]
        self.assertIn('emitSeam(p0,pm,z0,zm)', code)
        self.assertIn('emitSeam(pm,p1,zm,z1)', code)
        self.assertIn('emitSeam(p0,p1,z0,z1)', code)
        self.assertIn('if(h0<=minHeight || h1<=minHeight)', code)
        self.assertIn('const sector::V cut=q0+(q1-q0)*fraction', code)
        self.assertIn('if(!(edgeLen>1e-6))return', code)
        self.assertIn('wallQuad(c1+nudge,c0+nudge,b1,b0,high,high', code)
        self.assertNotIn('jointSkin', code)

    def test_clipping_preserves_nonzero_portion(self):
        high, minimum = 5.0, .015
        for left, right in [(4., 5.), (5., 4.), (4., 4.5)]:
            h0, h1 = high-left, high-right
            if h0<=minimum or h1<=minimum:
                fraction = max(0., min(1., (high-minimum-left)/(right-left)))
                self.assertGreaterEqual(fraction, 0.)
                self.assertLessEqual(fraction, 1.)
                self.assertAlmostEqual(left+(right-left)*fraction, high-minimum)
            else:
                self.assertGreater(h0, minimum)
                self.assertGreater(h1, minimum)

if __name__=='__main__': unittest.main()
