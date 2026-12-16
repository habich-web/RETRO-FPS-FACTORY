import pathlib
import unittest

SOURCE = pathlib.Path(__file__).resolve().parents[1] / 'engine' / 'src' / 'sector_demo.cpp'

class OrnamentRoomAttribution(unittest.TestCase):
    def test_filter_is_only_inside_ornament_loop(self):
        code = SOURCE.read_text(encoding='utf-8')
        self.assertEqual(code.count('std::getenv("RETRO_FPS_ORNAMENT_ROOM")'), 1)
        start = code.index('if(sectorOrnamentVisible && !isolateCathedralArchitecture')
        end = code.index('architecture(w,ornamentRoom,roomIndex,art', start)
        segment = code[start:end]
        self.assertIn('std::to_string(roomIndex))continue;', segment)
        self.assertIn('setRoomLights(ornamentRoom,game.factorySeed);', segment)
        self.assertLess(segment.index('std::to_string(roomIndex))continue;'), segment.index('setRoomLights(ornamentRoom,game.factorySeed);'))

if __name__ == '__main__':
    unittest.main()
