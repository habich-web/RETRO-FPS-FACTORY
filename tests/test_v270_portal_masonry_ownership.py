from pathlib import Path
import unittest

SRC = Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp"

class PortalMasonryOwnership(unittest.TestCase):
    def test_shared_portal_uses_cathedral_stone_on_either_side(self):
        source = SRC.read_text(encoding="utf-8")
        self.assertIn("struct PortalMasonryScope", source)
        self.assertIn("gothicMasonryRoom=gothicMasonryRoom||cathedralEdge", source)
        self.assertIn("isGothicMasonryKind(w.rooms[resolvedWallNeighbor].kind)", source)
        self.assertIn("~PortalMasonryScope(){gothicMasonryRoom=previous;}", source)
        self.assertIn("int resolvedWallNeighbor=wall.neighbor", source)

if __name__ == "__main__": unittest.main()
