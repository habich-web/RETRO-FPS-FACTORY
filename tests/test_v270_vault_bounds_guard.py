"""Static contract: adaptive vault normalization must remain finite on thin rooms."""
import pathlib
import unittest

SRC = pathlib.Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp'

class VaultBoundsGuard(unittest.TestCase):
    def test_adaptive_vault_denominators_clamped(self):
        source = SRC.read_text(encoding='utf-8')
        self.assertIn('sx=std::max(1e-5,maxX-minX)', source)
        self.assertIn('sy=std::max(1e-5,maxY-minY)', source)
        self.assertIn('2.*(p.x-minX)/sx', source)
        self.assertIn('2.*(p.y-minY)/sy', source)

if __name__ == '__main__':
    unittest.main()
