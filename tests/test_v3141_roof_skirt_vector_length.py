import pathlib
import re
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "engine/src/sector_demo.cpp").read_text(encoding="utf-8")

class RoofSkirtVectorLengthTests(unittest.TestCase):
    def test_no_undefined_sector_len_calls(self):
        self.assertNotRegex(SOURCE, r"sector::len\s*\(")

    def test_uv_lengths_use_supported_len2(self):
        self.assertIn("std::sqrt(sector::len2(skirtA-boundary.a))", SOURCE)
        self.assertIn("std::sqrt(sector::len2(skirtB-boundary.a))", SOURCE)

    def test_uv_offsets_keep_half_scale(self):
        self.assertRegex(SOURCE, r"const double uv0=std::sqrt\(sector::len2\(skirtA-boundary.a\)\)\*\.5;")
        self.assertRegex(SOURCE, r"const double uv1=std::sqrt\(sector::len2\(skirtB-boundary.a\)\)\*\.5;")

if __name__ == "__main__":
    unittest.main()
