from pathlib import Path
import unittest

src = (Path(__file__).resolve().parents[1] / 'engine/src/renderer.cpp').read_text()

class RoofBackingHeightTests(unittest.TestCase):
 def test_procedural_height_samples(self):
  self.assertIn('void drawOwnedRoofBackingTile(const World& w', src)
  self.assertIn('w.ceilingHeight(sampleX,sampleY)', src)
  self.assertIn('const double h00=backingHeight(x,y)', src)
  self.assertIn('const double h11=backingHeight(x+1,y+1)', src)
 def test_both_render_paths_use_same_geometry(self):
  self.assertEqual(src.count('drawOwnedRoofBackingTile(w,x,y,'),2)
  self.assertNotIn('texturedVertex(x,1.012,y+1',src)
 def test_footprint_and_depth_preserved(self):
  self.assertIn('roofFootprintVisible',src)
  self.assertIn('glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL)',src)

if __name__=='__main__': unittest.main()
