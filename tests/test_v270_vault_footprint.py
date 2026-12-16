from pathlib import Path
import unittest

SOURCE = Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp'

class VaultFootprintTest(unittest.TestCase):
    def test_bounding_box_area_rejects_nonrectangular_vaults(self):
        source = SOURCE.read_text()
        function = source.split('bool roomHasVaultCanopy(', 1)[1].split('sector::V roomFacingNormal', 1)[0]
        self.assertIn('std::abs(std::abs(twiceArea)*.5-boxArea)', function)
        self.assertIn('return false', function.split('std::abs(std::abs(twiceArea)*.5-boxArea)', 1)[1].split(';', 1)[0])

if __name__ == '__main__':
    unittest.main()
