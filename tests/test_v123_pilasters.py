from pathlib import Path
import unittest

class PilasterChecks(unittest.TestCase):
    def test_overhead_cluster_geometry_present(self):
        src=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
        start=src.index("// v1.23: paired hanging clustered pilasters")
        end=src.index("// Crown boss visually",start)
        block=src[start:end]
        self.assertIn("for(int endpoint=-1;endpoint<=1;endpoint+=2)",block)
        self.assertIn("for(int flank=-1;flank<=1;flank+=2)",block)
        self.assertIn("architecturalBox",block)
        self.assertNotIn("w.rows",block)
        self.assertNotIn("collision",block.split("// The tapered")[1])

if __name__ == "__main__": unittest.main()
