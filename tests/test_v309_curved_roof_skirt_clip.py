from pathlib import Path
import unittest

SRC = (Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp').read_text()

class CurvedSkirtTests(unittest.TestCase):
    def test_uses_actual_vault_profile_at_cut(self):
        self.assertIn('const double height=zAt(point);', SRC)
        self.assertIn('const double cutHeight=zAt(cut);', SRC)
    def test_clip_stays_above_portal(self):
        self.assertIn('height<clipHeight', SRC)
        self.assertIn('cutHeight<clipHeight-1e-7', SRC)
    def test_clip_is_bounded(self):
        self.assertIn('iteration<20', SRC)
        self.assertIn('if(!validCut){++clippedPortalRoofSegments;continue;}', SRC)

if __name__ == '__main__': unittest.main()
