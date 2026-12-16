from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/"engine/src/renderer.cpp").read_text()
class CrossingBraces(unittest.TestCase):
 def test_braces(self):
  self.assertIn("v2.407: open transverse roof bracing",S)
  self.assertIn("for(int segment=0;segment<8;++segment)",S)
  self.assertIn("for(int quadrantX=-1;quadrantX<=1;quadrantX+=2)",S)
 def test_open_lantern(self):
  self.assertIn("Four narrow perimeter rails, not a solid ceiling plate.",S)
  self.assertIn("for(int tier=0;tier<4;++tier)",S)
 def test_version(self):self.assertEqual((R/"VERSION").read_text().strip(),"2.409.0")
