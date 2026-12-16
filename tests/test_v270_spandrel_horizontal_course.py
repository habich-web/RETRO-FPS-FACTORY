import pathlib
import unittest

SOURCE = pathlib.Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp'

class SpandrelHorizontalCourseTest(unittest.TestCase):
    def test_course_bottom_is_horizontal_and_roof_clipped(self):
        code = SOURCE.read_text(encoding='utf-8')
        self.assertIn('const double bottom0=low,bottom1=low;', code)
        self.assertIn('const double cap0=std::min(top0,hi),cap1=std::min(top1,hi);', code)
        self.assertIn('const double fraction=std::clamp((.015-h0)/(h1-h0)', code)

if __name__ == '__main__':
    unittest.main()
