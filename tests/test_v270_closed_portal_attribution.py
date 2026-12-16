from pathlib import Path
import unittest

SOURCE = Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp'

class ClosedPortalAttribution(unittest.TestCase):
    def test_closed_door_resolves_reciprocal_room_before_filtering(self):
        s = SOURCE.read_text()
        start = s.index('int resolvedWallNeighbor=wall.neighbor;')
        end = s.index(' // A portal is shared by two rooms.', start)
        block = s[start:end]
        self.assertIn('validDoorWall(door,wallIndex)', block)
        self.assertIn('resolvedWallNeighbor=doorNeighbor;break;', block)
        self.assertIn('hasValidPortalNeighbor', block)
        self.assertIn('isolatePass=="solid_walls" && !hasValidPortalNeighbor', block)
        self.assertIn('isolatePass=="portals" && hasValidPortalNeighbor', block)
    def test_ledger_uses_resolved_neighbor(self):
        s=SOURCE.read_text()
        self.assertIn('w.rooms[resolvedWallNeighbor].kind',s)
        self.assertIn("<<resolvedWallNeighbor<<','",s)

if __name__ == '__main__': unittest.main()
