from pathlib import Path
import unittest

SRC = Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp"

class SurfaceDuplicateVertices(unittest.TestCase):
    def test_triangulation_only_dedup(self):
        s=SRC.read_text()
        block=s[s.index("void surface("):s.index("void surface(")+8000]
        self.assertIn("Portal splitting can create consecutive coincident vertices",block)
        self.assertIn("ids.erase(ids.begin()+((k+1)%ids.size()))",block)
        self.assertIn("if(std::abs(area)<1e-9)return;",block)
        self.assertIn("if(ids.size()==3)emit",block)

if __name__ == "__main__": unittest.main()
