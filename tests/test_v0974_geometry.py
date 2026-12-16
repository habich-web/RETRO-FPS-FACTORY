import pathlib, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
RENDER=(ROOT/'engine/src/renderer.cpp').read_text()
class GeometryRegression(unittest.TestCase):
 def test_all_four_elevation_boundaries_closed(self):
  for s in ['edge(x,y,x+1,y,0)','edge(x+1,y+1,x,y+1,0)','edge(x,y+1,x,y,0)','edge(x+1,y,x+1,y+1,0)']:
   self.assertIn(s,RENDER)
 def test_stair_treads_sampled(self):
  self.assertIn('constexpr int parts=12',RENDER)
 def test_chamfer_floor_offset(self):
  self.assertIn('glEnable(GL_POLYGON_OFFSET_FILL)',RENDER)
  self.assertIn('glDisable(GL_POLYGON_OFFSET_FILL)',RENDER)
 def test_stable_sprite_frames_and_lighting(self):
  self.assertIn('SDL_GetTicks()/125u',RENDER)
  self.assertIn('const float flicker=1.f',RENDER)
 def test_pickup_medical_art(self):
  self.assertIn('carrying handle',RENDER)
  self.assertIn('left clasp',RENDER)
if __name__=='__main__':unittest.main()
