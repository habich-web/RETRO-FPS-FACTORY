from pathlib import Path
import unittest

class WallLedgerDedup(unittest.TestCase):
    def test_unique_wall_rows(self):
        src=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
        self.assertIn("std::set<std::pair<size_t,size_t>> loggedWalls",src)
        self.assertIn("loggedWalls.insert({i,wallIndex}).second",src)
        self.assertIn("#include <set>",src)

if __name__ == "__main__": unittest.main()
