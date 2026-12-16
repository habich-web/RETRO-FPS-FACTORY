"""Static regression gates for semantic architectural placement."""
from pathlib import Path
import unittest
SRC=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
class Architecture(unittest.TestCase):
 def test_room_purposes(self):
  for token in ('int roomPurpose(', 'districtX=x>=0?x/7', 'districtY=y>=0?y/7', 'return 1+int(h%5u)', 'if(zone==2)return 2'):
   self.assertIn(token,SRC)
 def test_coherent_materials(self):
  self.assertIn('architecturalWallMaterial(w,x,y,combat.profile.palette)',SRC)
  self.assertIn('architecturalMaterial(w,x,y,combat.profile.palette)',SRC)
  self.assertIn('if(zone==0)return 0',SRC)
  self.assertIn('if(zone==3)return 2',SRC)
 def test_contextual_props(self):
  self.assertIn('purpose!=3 && purpose!=5',SRC)
  self.assertIn('purpose==4?1u:purpose==2?2u',SRC)
 def test_safety(self):
  self.assertIn('if(w.solid(nx,ny)||spatialZone(w,nx,ny)!=zone)continue;',SRC)
  self.assertIn('no opaque freestanding props in walkable tiles',SRC)
if __name__=='__main__':unittest.main()
