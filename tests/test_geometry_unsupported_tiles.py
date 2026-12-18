import sys
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from generator.geometry_validation import validate_level

class UnsupportedTileTests(unittest.TestCase):
    def test_unknown_tile_cannot_bridge_rooms(self):
        issues = validate_level('#####\n#.?.#\n#####', exit_pos=(3, 1))
        self.assertIn('unsupported tile', issues)
        self.assertIn('exit unreachable', issues)
        self.assertIn('disconnected walkable tiles: 1', issues)

    def test_unknown_spawn_is_blocked(self):
        self.assertIn('spawn blocked', validate_level('###\n#?#\n###'))

    def test_valid_corridor(self):
        self.assertEqual(validate_level('#####\n#...#\n#####', exit_pos=(3, 1)), [])

if __name__ == '__main__':
    unittest.main()
