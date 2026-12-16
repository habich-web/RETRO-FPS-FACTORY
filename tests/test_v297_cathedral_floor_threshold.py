import pathlib, unittest
SRC=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
START=SRC.index('// v2.100: A reciprocal room portal')
END=SRC.index('// v2.70 wall ownership ledger:',START)
BLOCK=SRC[START:END]
class CathedralFloorThreshold(unittest.TestCase):
 def test_only_reciprocal_indoor_cathedral_portal(self):
  for token in ('!r.outdoor','!isGothicMasonryKind(r.kind)','hasValidPortalNeighbor','!w.rooms[resolvedWallNeighbor].outdoor','isGothicMasonryKind(w.rooms[resolvedWallNeighbor].kind)'):
   self.assertIn(token,BLOCK)
 def test_visual_floor_not_collision(self):
  for token in ('roomFacingNormal(r,span)','r.floorAt(nearA)','r.floorAt(farB)','art.cathedralFloor','PrimitivePassScope thresholdPass("floor")'):
   self.assertIn(token,BLOCK)
  self.assertNotIn('game.doors.push_back',BLOCK)
 def test_rejects_invalid_geometry(self):
  for token in ('std::isfinite(length2)','length2>1e-6','length2<144.0','std::isfinite(z0)','std::isfinite(z3)'):
   self.assertIn(token,BLOCK)
 def test_restores_gl_state(self):
  self.assertIn('if(cullEnabled)glDisable(GL_CULL_FACE)',BLOCK)
  self.assertIn('if(cullEnabled)glEnable(GL_CULL_FACE)',BLOCK)
  self.assertIn('glColor4fv(previousColor)',BLOCK)
if __name__=='__main__':unittest.main()
