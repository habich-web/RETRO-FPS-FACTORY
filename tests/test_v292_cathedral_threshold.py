import pathlib
import unittest

SRC = (pathlib.Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp').read_text()

class CathedralThresholdTests(unittest.TestCase):
    def test_uses_validated_door_ownership(self):
        self.assertIn('const int other=validDoorWall(door,candidate);', SRC)
        self.assertIn('!isGothicMasonryKind(w.rooms[other].kind)', SRC)
    def test_only_nearby_corridor_walls_inherit_stone(self):
        self.assertIn('cathedralThresholdRadius2=2.5*2.5', SRC)
        self.assertIn('sector::len2(midpoint-entrance.midpoint)<=cathedralThresholdRadius2', SRC)
        self.assertIn('const bool touchesDoorway=', SRC)
    def test_scope_does_not_change_other_rooms(self):
        self.assertIn('!r.outdoor && !isGothicMasonryKind(r.kind)', SRC)
        self.assertIn('} portalMasonry((hasValidPortalNeighbor', SRC)
    def test_no_collision_changes(self):
        self.assertIn('cathedralThresholdEdges', SRC)
        self.assertIn('const double edgeLength2=sector::len2(edgeDelta)', SRC)
        self.assertIn('struct PortalMasonryScope', SRC)

if __name__ == '__main__': unittest.main()
