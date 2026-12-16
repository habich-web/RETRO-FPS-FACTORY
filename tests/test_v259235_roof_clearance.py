from pathlib import Path
import unittest

SOURCE = (Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp").read_text()

class RoofClearanceTests(unittest.TestCase):
    def test_shared_bay_spacing(self):
        self.assertIn("const int bays=cathedral::bays(length).count;", SOURCE)
    def test_crossing_band_clearance(self):
        self.assertIn("if(u0<.042 && u1>-.042)continue;", SOURCE)
    def test_roof_contrast(self):
        self.assertIn("const float edgeShade=std::clamp(float(.84+", SOURCE)
    def test_doorway_guard(self):
        self.assertIn("if(wall.neighbor>=0 || doorway)continue;", SOURCE)

if __name__ == "__main__": unittest.main()
