from pathlib import Path
import unittest

ROOT=Path(__file__).resolve().parents[1]
class FanTracery(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.s=(ROOT/'engine/src/sector_demo.cpp').read_text()
        cls.b=cls.s.split('// v2.124: wall-owned fan-tracery ribs')[1].split('// v2.118:')[0]
    def test_solid_backed_bay_insertion(self):
        self.assertIn('panelHigh>archivoltApex+.15',self.b)
        self.assertIn('frameHalf>.60',self.b)
    def test_three_open_ribs_each_side(self):
        self.assertIn('rib<3',self.b)
        self.assertIn('side<=1;side+=2',self.b)
        self.assertNotIn('wallQuad(',self.b)
    def test_bounded_geometry(self):
        self.assertIn('std::min(panelHigh-.095,archivoltApex+.045)',self.b)
        self.assertIn('fanTop>fanBase+.20',self.b)
    def test_release_identity(self):
        self.assertGreaterEqual(tuple(map(int,(ROOT/'VERSION').read_text().strip().split('.'))),(2,124,0))
if __name__=='__main__': unittest.main()
