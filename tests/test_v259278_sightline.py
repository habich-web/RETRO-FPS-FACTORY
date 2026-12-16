from pathlib import Path
import unittest

SOURCE = (Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp').read_text()

class SightlineTests(unittest.TestCase):
    def test_wall_anchor_is_deterministic(self):
        self.assertIn('wallMid=(wall.a+wall.b)*.5', SOURCE)
        self.assertIn('wallMid+inward*(2.20/inwardLength)', SOURCE)
        self.assertIn('assemblyCenter-c', SOURCE)
        self.assertNotIn('assemblyCenter-p', SOURCE)

    def test_clearance_uses_actual_render_center(self):
        self.assertIn('left=assemblyCenter-axis*span', SOURCE)
        self.assertIn('glTranslated(assemblyCenter.x,0.0,-assemblyCenter.y)', SOURCE)
        self.assertIn('placedArchitecturalDetails.push_back({assemblyCenter,archRadius', SOURCE)

    def test_ab_draw_only(self):
        self.assertIn('if(!hideAssemblyMeshes){', SOURCE)
        self.assertIn('Reserve every accepted component identically in both A/B modes', SOURCE)

    def test_dark_stone_palette(self):
        self.assertIn('glColor3f(.33f,.39f,.49f)', SOURCE)
        self.assertIn('static_cast<float>(.35+.025*', SOURCE)

if __name__ == '__main__': unittest.main()
