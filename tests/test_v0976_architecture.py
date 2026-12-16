import pathlib, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class ArchitectureContract(unittest.TestCase):
 def test_composed_wall_is_room_limited(self):
  s=(ROOT/'engine/src/renderer.cpp').read_text()
  self.assertIn('void drawComposedWall(',s)
  self.assertIn('if(zone!=1 && zone!=2)continue;',s)
  self.assertIn('drawComposedWall(w,x,y,combat.profile.palette',s)
 def test_ceiling_preserves_outdoors_and_stairs(self):
  s=(ROOT/'engine/src/renderer.cpp').read_text()
  self.assertIn('if(outdoor(w,x,y) || spatialZone(w,x,y)!=1)return;',s)
  self.assertIn("if(w.rows[y][x]!='.')return;",s)
  self.assertIn('drawComposedCeiling(w,x,y,combat.profile.palette',s)
 def test_existing_elevation_and_scripts(self):
  s=(ROOT/'engine/src/world.cpp').read_text()
  for c in ('r','R','s','S','C'):self.assertIn("c=='"+c+"'",s)
  for f in ('BUILD_AND_LAUNCH.bat','GENERATE_GAME.bat','LAUNCH_GAME.bat','tools/artifact_hash.py'):
   self.assertTrue((ROOT/f).is_file(),f)
if __name__=='__main__':unittest.main()
