from pathlib import Path
import unittest

SOURCE = Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp'

class CeilingAttributionTest(unittest.TestCase):
    def test_capture_only_filter(self):
        code = SOURCE.read_text(encoding='utf-8')
        self.assertIn('RETRO_FPS_CEILING_ROOM', code)
        self.assertIn('!ceilingRoomFilter ||', code)
        self.assertIn('std::to_string(i)', code)
        self.assertIn('isolatePass!="ceiling" && ceilingRoomAllowed', code)
        self.assertEqual(code.count('RETRO_FPS_CEILING_ROOM'), 1)

if __name__ == '__main__': unittest.main()
