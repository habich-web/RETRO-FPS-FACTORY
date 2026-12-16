from pathlib import Path
import unittest

SOURCE = Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp'

class PortalNeighborBounds(unittest.TestCase):
    def test_curved_shared_portal_checks_neighbor_before_dereference(self):
        text = SOURCE.read_text(encoding='utf-8')
        anchor = 'if(wall.neighbor>=0 && static_cast<size_t>(wall.neighbor)<w.rooms.size() && int(i)<wall.neighbor){'
        self.assertIn(anchor, text)
        block = text[text.index(anchor):]
        self.assertLess(block.index(anchor), block.index('const auto& other=w.rooms[wall.neighbor];'))

if __name__ == '__main__':
    unittest.main()
