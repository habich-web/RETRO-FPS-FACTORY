from pathlib import Path
import unittest
class WallLedgerTest(unittest.TestCase):
    def test_ledger_is_opt_in_and_material_scoped(self):
        source = (Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp').read_text()
        self.assertIn('RETRO_FPS_WALL_LEDGER', source)
        self.assertIn('cathedral_wall_material_ledger.csv', source)
        self.assertIn('int(gothicMasonryRoom)', source)
        self.assertIn('wall.a.x', source)
        self.assertIn('wall.b.y', source)
if __name__ == '__main__': unittest.main()
