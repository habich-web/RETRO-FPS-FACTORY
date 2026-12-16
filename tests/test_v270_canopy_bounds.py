import pathlib
import unittest

SOURCE = pathlib.Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp"

class CanopyBoundsTest(unittest.TestCase):
    def test_four_sided_canopy_validates_finite_positive_bounds(self):
        source = SOURCE.read_text(encoding="utf-8")
        self.assertIn("const bool validCanopyBounds=std::isfinite(sx) && std::isfinite(sy)", source)
        self.assertIn("std::isfinite(h) && sx>1e-5 && sy>1e-5 && h>1e-5", source)
        self.assertIn("if(validCanopyBounds && cathedral::hasVaultCanopy", source)

if __name__ == "__main__":
    unittest.main()
