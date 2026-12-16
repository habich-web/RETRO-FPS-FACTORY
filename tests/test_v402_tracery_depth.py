from pathlib import Path
import unittest
r=Path(__file__).resolve().parents[1]
s=(r/'engine/src/renderer.cpp').read_text()
class TraceryDepth(unittest.TestCase):
 def test_recess(self):
  self.assertIn('v2.402: recessed paired tracery',s)
  self.assertIn('const double recess=fixed-sign*.032',s)
  self.assertIn('for(int bar=0;bar<3;++bar)',s)
 def test_existing_structure(self):
  self.assertIn('v2.401: paired open tracery screens',s)
  self.assertIn('v2.400: roof crest ownership',s)
 def test_version(self):self.assertEqual((r/'VERSION').read_text().strip(),'2.409.0')
