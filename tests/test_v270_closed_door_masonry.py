import pathlib
import unittest

SOURCE = pathlib.Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp"

class ClosedDoorMasonryTest(unittest.TestCase):
    def test_closed_door_uses_reciprocal_owner(self):
        text = SOURCE.read_text()
        start = text.index('int resolvedWallNeighbor=wall.neighbor;')
        end = text.index(' // A portal is shared by two rooms.', start)
        block = text[start:end]
        self.assertIn('validDoorWall(door,wallIndex)', block)
        self.assertIn('resolvedWallNeighbor=doorNeighbor;break;', block)
        self.assertIn('hasValidPortalNeighbor', block)
        self.assertIn('static_cast<size_t>(resolvedWallNeighbor)<w.rooms.size()', block)

if __name__ == '__main__': unittest.main()
