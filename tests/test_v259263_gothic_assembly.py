from pathlib import Path
import unittest

SOURCE = Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp"

class GothicAssembly(unittest.TestCase):
    @classmethod
    def setUpClass(cls): cls.source = SOURCE.read_text()
    def test_tiered_supports(self):
        self.assertIn("Three-dimensional pier: recessed shaft", self.source)
        self.assertIn("assemblyStats.meshBlocks+=3", self.source)
    def test_keystone(self):
        self.assertIn("Projecting keystone relief", self.source)
        self.assertIn("archBottom+.58", self.source)
    def test_variation(self): self.assertIn("(ri+k)%3", self.source)
    def test_clearance(self):
        self.assertIn("archRadius=.96", self.source)
        self.assertIn("architecture::invalidOverlap(piece,existing,.20)", self.source)

if __name__ == "__main__": unittest.main()
