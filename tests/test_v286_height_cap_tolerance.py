import pathlib
import unittest

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp").read_text()

class HeightCapToleranceTests(unittest.TestCase):
    def test_height_cap_uses_matching_portal_tolerance(self):
        block = SOURCE.split("// v2.86: use the same 4 cm endpoint tolerance",1)[1].split("const bool matchedPhysicalPortal",1)[0]
        self.assertIn("sector::len2(p-q)<=.04*.04",block)
        self.assertIn("std::isfinite(p.x)",block)
        self.assertNotIn("hypot(p.x-q.x,p.y-q.y)<.002",block)
    def test_height_cap_reciprocal_validation_retained(self):
        block = SOURCE.split("const bool matchedPhysicalPortal",1)[1].split("const bool eitherVault",1)[0]
        self.assertIn("back.neighbor!=int(i) && back.neighbor!=-1",block)
        self.assertIn("samePoint(back.a,wall.a)",block)
        self.assertIn("samePoint(back.a,wall.b)",block)

if __name__ == "__main__": unittest.main()
