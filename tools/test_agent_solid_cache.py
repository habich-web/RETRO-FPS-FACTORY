import pathlib
import unittest

class SolidCacheContract(unittest.TestCase):
    def test_exact_map_invalidation_and_separate_epoch(self):
        source = (pathlib.Path(__file__).resolve().parents[1] / "engine/src/renderer.cpp").read_text()
        self.assertIn("solidGeometryRows!=w.rows", source)
        self.assertIn("solidGeometryRows=w.rows", source)
        self.assertIn("++solidGeometryEpoch==0", source)
        self.assertIn("solidGeometryReady[i]!=architecturalQueryCache.solidGeometryEpoch", source)
        self.assertIn("solidGeometryReady[i]=architecturalQueryCache.solidGeometryEpoch", source)
        self.assertNotIn("solidGeometryReady[i]!=architecturalQueryCache.frameEpoch", source)

if __name__ == "__main__":
    unittest.main()
