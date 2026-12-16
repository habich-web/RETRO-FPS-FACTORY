from pathlib import Path
import unittest

SOURCE = Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp"

class WallRoomAttributionTest(unittest.TestCase):
    def test_wall_room_filter_is_opt_in_and_precedes_submission(self):
        src = SOURCE.read_text(encoding="utf-8")
        start = src.index('const char* wallRoomFilter=std::getenv("RETRO_FPS_WALL_ROOM")')
        wall = src.index('WallAuditScope auditScope(', start)
        segment = src[start:wall]
        self.assertIn('!wallRoomFilter ||', segment)
        self.assertIn('std::to_string(i)', segment)
        self.assertIn('if(!includeWallRoom)continue;', segment)
        self.assertLess(segment.index('if(!includeWallRoom)continue;'), segment.index('if(isolatePass=="solid_walls"'))

if __name__ == "__main__": unittest.main()
